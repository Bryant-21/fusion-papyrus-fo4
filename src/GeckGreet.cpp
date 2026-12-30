#include "pch.h"

#include "GameIDs.h"
#include "Geck.h"
#include "GeckGreet.h"
#include "GeckGreetPure.h"

#include "fusionframework/CoSave.h"
#include "fusionframework/Task.h"
#include "fusionui/fo4/MenuRefs.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <mutex>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace fusionpapyrus::geck::greet {
namespace {
constexpr std::uint32_t kRecord = 'GLAT';
constexpr std::uint32_t kRecordVersion = 1;
constexpr std::uint16_t kGetGlobalValue = 74;
constexpr std::uint16_t kGreetingSubtype = 118;
constexpr std::uint32_t kOncePerDay = 0x400;

RE::TESPackage* CurrentPackage(RE::Actor* a_actor)
{
    using GetCurrentPackageFn = RE::TESPackage* (*)(RE::Actor*);
    static REL::Relocation<GetCurrentPackageFn> getCurrentPackage{ ids::ActorGetCurrentPackage };
    return getCurrentPackage(a_actor);
}

// The converter's latch is a force greet's first condition, GetGlobalValue(<prefix>_GreetSpent_<package>) == 0; the
// EditorID tells it from a converted package's own global test.
RE::TESGlobal* LatchOf(const RE::TESPackage* a_package)
{
    const auto* first = a_package ? a_package->packConditions.head : nullptr;
    if (!first || first->data.functionData.function.underlying() != kGetGlobalValue) return nullptr;
    auto* form = static_cast<RE::TESForm*>(first->data.functionData.param[0]);
    auto* global = form ? form->As<RE::TESGlobal>() : nullptr;
    const std::string_view editorID{ global && global->formEditorID.c_str() ? global->formEditorID.c_str() : "" };
    return editorID.find("_GreetSpent_") != std::string_view::npos ? global : nullptr;
}

std::int32_t Today()
{
    const auto* calendar = RE::Calendar::GetSingleton();
    return calendar && calendar->gameDaysPassed ? static_cast<std::int32_t>(std::floor(calendar->gameDaysPassed->value)) : 0;
}

bool DialogueMenuOpen()
{
    static const RE::BSFixedString dialogueMenu("DialogueMenu");
    return fusionui::fo4::menurefs::IsOpen(dialogueMenu);
}

std::mutex lock;
std::vector<pure::Latch> latches;
// Actors running a latched force greet, by FormID.
std::unordered_map<RE::TESFormID, pure::Nudge> greeters;

// Actors in the talk their force greet opened. Read on the actor update threads.
std::mutex holdsLock;
std::unordered_map<RE::TESFormID, pure::Hold> holds;
std::atomic_bool anyHolds{};

void Hold(RE::TESFormID a_speaker)
{
    const std::scoped_lock guard(holdsLock);
    holds[a_speaker] = {};
    anyHolds = true;
}

void TickHolds(bool a_menu)
{
    std::vector<RE::TESFormID> over;
    {
        const std::scoped_lock guard(holdsLock);
        std::erase_if(holds, [&](auto& a_hold) {
            auto* actor = RE::TESForm::GetFormByID<RE::Actor>(a_hold.first);
            const bool loaded = actor && actor->Get3D() && !actor->IsDisabled() && !actor->IsDead(false);
            if (!pure::Over(a_hold.second, loaded, a_menu, loaded && actor->IsTalking())) return false;
            if (loaded) over.push_back(a_hold.first);
            return true;
        });
        anyHolds = !holds.empty();
    }
    for (const auto id : over) {
        if (auto* actor = RE::TESForm::GetFormByID<RE::Actor>(id)) Reevaluate(actor);
    }
}

void Spend(RE::Actor* a_speaker, const RE::TESPackage* a_package, RE::TESGlobal* a_latch)
{
    a_latch->value = 1.0F;
    const bool daily = (a_package->data.packFlags & kOncePerDay) != 0;
    {
        const std::scoped_lock guard(lock);
        latches.push_back({ a_latch->GetFormID(), a_speaker->GetFormID(), daily ? Today() : pure::kUntilAway });
        greeters.erase(a_speaker->GetFormID());
    }
    spdlog::info("Fusion:Geck: {:08X}'s force greet {:08X} is spent {}", a_speaker->GetFormID(), a_package->GetFormID(),
        daily ? "for the day" : "until the player leaves");
}

// The greet is spent as its greeting starts: by the menu's close the engine may have restarted the package.
class GreetingSink final : public RE::BSTEventSink<RE::TESTopicInfoEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESTopicInfoEvent& a_event, RE::BSTEventSource<RE::TESTopicInfoEvent>*) override
    {
        if (a_event.eventType.get() != RE::TESTopicInfoEvent::EventType::kBegin) return RE::BSEventNotifyControl::kContinue;
        auto* ref = a_event.speakerRef.get();
        auto* speaker = ref ? ref->As<RE::Actor>() : nullptr;
        const auto* info = RE::TESForm::GetFormByID<RE::TESTopicInfo>(a_event.topicInfoFormID);
        if (!speaker || !info || !info->parentTopic || info->parentTopic->data.subtype != kGreetingSubtype) return RE::BSEventNotifyControl::kContinue;
        const auto* package = CurrentPackage(speaker);
        auto* latch = LatchOf(package);
        if (!latch || latch->value != 0.0F) return RE::BSEventNotifyControl::kContinue;
        Hold(speaker->GetFormID());
        // A greeting said only once leaves the next one due, as General Oliver's two talks at the Legate's camp.
        const bool once = info->data.flags.any(RE::TOPIC_INFO_DATA::TOPIC_INFO_FLAGS::kSayOnce);
        if (!once || (package->data.packFlags & kOncePerDay) != 0) Spend(speaker, package, latch);
        return RE::BSEventNotifyControl::kContinue;
    }
};

class PackageSink final : public RE::BSTEventSink<RE::TESPackageEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESPackageEvent& a_event, RE::BSTEventSource<RE::TESPackageEvent>*) override
    {
        const auto* actor = a_event.actorRef.get();
        if (!actor) return RE::BSEventNotifyControl::kContinue;
        const bool begins = a_event.eventType.get() == RE::TESPackageEvent::EventType::kBegin;
        const bool latched = begins && LatchOf(RE::TESForm::GetFormByID<RE::TESPackage>(a_event.packageFormID));
        const std::scoped_lock guard(lock);
        if (latched) greeters[actor->GetFormID()] = {};
        else if (begins || a_event.eventType.get() == RE::TESPackageEvent::EventType::kEnd) greeters.erase(actor->GetFormID());
        return RE::BSEventNotifyControl::kContinue;
    }
};

GreetingSink greetingSink;
PackageSink packageSink;

bool Busy()
{
    if (anyHolds) return true;
    const std::scoped_lock guard(lock);
    return !latches.empty() || !greeters.empty();
}

pure::Where WhereIs(RE::Actor* a_actor, RE::PlayerCharacter& a_player, bool a_menu)
{
    if (!a_actor || !a_actor->Get3D() || a_actor->IsDisabled()) return {};
    const auto* cell = a_actor->parentCell;
    const auto* playerCell = a_player.parentCell;
    return { .loaded = true,
        .distance = a_actor->GetPosition().GetDistance(a_player.GetPosition()),
        .sameCell = cell == playerCell,
        .interior = (cell && cell->IsInterior()) || (playerCell && playerCell->IsInterior()),
        .talking = a_menu || a_actor->IsTalking() };
}

void Tick()
{
    if (const auto* ui = RE::UI::GetSingleton(); !ui || ui->GameIsPaused()) return;
    auto* player = RE::PlayerCharacter::GetSingleton();
    if (!player) return;
    const bool menu = DialogueMenuOpen();
    TickHolds(menu);
    const auto today = Today();
    std::vector<pure::Latch> cleared;
    std::vector<RE::TESFormID> nudged;
    {
        const std::scoped_lock guard(lock);
        std::erase_if(latches, [&](const pure::Latch& a_latch) {
            if (!pure::Cleared(a_latch, today, WhereIs(RE::TESForm::GetFormByID<RE::Actor>(a_latch.speaker), *player, menu))) return false;
            cleared.push_back(a_latch);
            return true;
        });
        for (auto& [id, nudge] : greeters) {
            auto* actor = RE::TESForm::GetFormByID<RE::Actor>(id);
            const auto where = WhereIs(actor, *player, menu);
            const auto* latch = where.loaded ? LatchOf(CurrentPackage(actor)) : nullptr;
            // A sneaking player would pickpocket instead, as in Fusion:Geck.StartConversation.
            const bool idle = latch && latch->value == 0.0F && !where.talking && where.distance <= pure::kNudgeReach && !actor->IsDead(false) && !player->IsSneaking() && !player->IsInCombat();
            if (pure::Tick(nudge, idle)) nudged.push_back(id);
        }
    }
    for (const auto& latch : cleared) {
        if (auto* global = RE::TESForm::GetFormByID<RE::TESGlobal>(latch.global)) global->value = 0.0F;
        spdlog::info("Fusion:Geck: {:08X}'s force greet latch {:08X} is clear", latch.speaker, latch.global);
        if (auto* actor = RE::TESForm::GetFormByID<RE::Actor>(latch.speaker); actor && actor->Get3D()) Reevaluate(actor);
    }
    for (const auto id : nudged) {
        auto* actor = RE::TESForm::GetFormByID<RE::Actor>(id);
        if (!actor) continue;
        spdlog::info("Fusion:Geck: {:08X} stood by the player on its force greet with no conversation; activated", id);
        actor->ActivateRef(player, nullptr, 1, true, false, false);
    }
}

void Save(const F4SE::SerializationInterface* a_serialization)
{
    const std::scoped_lock guard(lock);
    if (!latches.empty() && !a_serialization->WriteRecord(kRecord, kRecordVersion, latches.data(), static_cast<std::uint32_t>(latches.size() * sizeof(pure::Latch)))) {
        spdlog::error("Fusion:Geck: spent force greet co-save write failed");
    }
}

bool LoadRecord(const F4SE::SerializationInterface* a_serialization, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length)
{
    if (a_type != kRecord) return false;
    if (a_version != kRecordVersion || a_length % sizeof(pure::Latch) != 0) {
        spdlog::error("Fusion:Geck: spent force greet record v{} of {} bytes skipped", a_version, a_length);
        return true;
    }
    std::vector<pure::Latch> saved(a_length / sizeof(pure::Latch));
    if (a_serialization->ReadRecordData(saved.data(), a_length) != a_length) return true;
    const std::scoped_lock guard(lock);
    for (auto latch : saved) {
        const auto global = a_serialization->ResolveFormID(latch.global);
        if (!global) continue;
        latch.global = *global;
        latch.speaker = a_serialization->ResolveFormID(latch.speaker).value_or(0);
        latches.push_back(latch);
    }
    return true;
}

void Revert()
{
    {
        const std::scoped_lock guard(holdsLock);
        holds.clear();
        anyHolds = false;
    }
    const std::scoped_lock guard(lock);
    latches.clear();
    greeters.clear();
}
}

bool Holds(const RE::Actor* a_actor)
{
    if (!anyHolds) return false;
    const std::scoped_lock guard(holdsLock);
    return holds.contains(a_actor->GetFormID());
}

void Load()
{
    fusionframework::cosave::Add({ Save, LoadRecord, Revert });
}

void OnGameDataReady()
{
    if (auto* source = RE::TESTopicInfoEvent::GetEventSource()) source->RegisterSink(&greetingSink);
    if (auto* source = RE::TESPackageEvent::GetEventSource()) source->RegisterSink(&packageSink);
    fusionframework::task::Every(std::chrono::milliseconds(pure::kTickMs), Busy, Tick);
}
}
