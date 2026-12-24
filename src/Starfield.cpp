#include "pch.h"

#include "EditorIdCache.h"
#include "Starfield.h"
#include "StarfieldPure.h"

#include "GameIDs.h"
#include "SkyrimPure.h"

#include "fusionui/fo4/MenuRefs.h"

#include <atomic>
#include <chrono>
#include <map>
#include <mutex>
#include <random>
#include <thread>

namespace fusionpapyrus::starfield {
namespace {
using Global = std::monostate;
using RE::BSScript::Variable;
constexpr std::uint32_t kRecordVersion = 1;

std::mutex lock;
pure::AvBook avBook;
pure::QuestTimers questTimers;
std::map<std::pair<std::uint32_t, std::uint32_t>, float> locationValues;  // (location, actor value) -> value
std::atomic_bool tickQueued;

RE::BSScript::IVirtualMachine* VM()
{
    const auto* game = RE::GameVM::GetSingleton();
    return game ? game->GetVM().get() : nullptr;
}

std::uint32_t Id(const RE::TESForm* a_form) { return a_form ? a_form->GetFormID() : 0; }

double GameHours()
{
    const auto* calendar = RE::Calendar::GetSingleton();
    return calendar ? calendar->GetHoursPassed() : 0.0;
}

void OnMainThread(std::function<void()> a_task)
{
    if (const auto* tasks = F4SE::GetTaskInterface()) tasks->AddTask(std::move(a_task));
}

// ---- triggers ----
// ActiveTriggers::ActiveTriggersA: BSTArray of 40-byte TrapTriggerInfo {trigger handle @0, hit ref handle @4, ...},
// one entry per reference inside a trigger. ActiveTriggers::GetNumRefsInTrigger (ObjectReference.GetTriggerObjectCount)
// reads it the same way, without TriggerDataLock.
struct TriggerEntry
{
    std::uint32_t trigger;
    std::uint32_t hit;
};

std::vector<TriggerEntry> TriggerEntries()
{
    std::vector<TriggerEntry> out;
    static REL::Relocation<std::uintptr_t> array{ ids::ActiveTriggers };
    const auto* data = *reinterpret_cast<const std::byte* const*>(array.address());
    const auto size = *reinterpret_cast<const std::uint32_t*>(array.address() + 0x10);
    for (std::uint32_t i = 0; data && i < size; ++i) {
        const auto* entry = data + i * 40;
        out.push_back({ *reinterpret_cast<const std::uint32_t*>(entry), *reinterpret_cast<const std::uint32_t*>(entry + 4) });
    }
    return out;
}

std::uint32_t HandleBits(RE::TESObjectREFR* a_ref)
{
    return a_ref ? a_ref->GetHandle().get_handle() : 0;
}

std::vector<std::uint32_t> RefsInTrigger(RE::TESObjectREFR* a_trigger)
{
    std::vector<std::uint32_t> out;
    const auto trigger = HandleBits(a_trigger);
    if (!trigger) return out;
    for (const auto& entry : TriggerEntries()) {
        if (entry.trigger == trigger) out.push_back(entry.hit);
    }
    return out;
}

bool InTrigger(const std::vector<std::uint32_t>& a_inside, RE::TESObjectREFR* a_ref)
{
    const auto bits = HandleBits(a_ref);
    return bits && std::ranges::find(a_inside, bits) != a_inside.end();
}

// ---- actors ----
template <class F>
void ForEachLoadedActor(F&& a_visit)
{
    if (auto* player = RE::PlayerCharacter::GetSingleton()) a_visit(player);
    if (auto* lists = RE::ProcessLists::GetSingleton()) {
        for (const auto& handle : lists->highActorHandles) {
            if (const auto actor = handle.get()) a_visit(actor.get());
        }
    }
}

std::vector<RE::Actor*> LivingActorsInRadius(float a_x, float a_y, float a_z, float a_radius)
{
    std::vector<RE::Actor*> out;
    const RE::NiPoint3 center{ a_x, a_y, a_z };
    ForEachLoadedActor([&](RE::Actor* actor) {
        if (!actor->IsDeleted() && !actor->IsDead(false) && actor->GetPosition().GetDistance(center) <= a_radius) out.push_back(actor);
    });
    return out;
}

// ---- events ----
void PackRef(RE::BSScript::IVirtualMachine& a_vm, RE::TESForm* a_form, std::uint32_t a_type, Variable& a_out)
{
    if (a_form) fusionframework::papyrus::PackForm(a_vm, a_type, a_form, a_out);
}

void DispatchAv(const pure::AvRegistration& a_reg)
{
    auto* vm = VM();
    auto* ref = RE::TESForm::GetFormByID(a_reg.ref);
    auto* av = RE::TESForm::GetFormByID(a_reg.av);
    if (!vm || !ref || !av) return;
    static constexpr const char* kEvents[] = { "OnActorValueChanged", "OnActorValueGreaterThan", "OnActorValueLessThan" };
    const RE::BSTThreadScrapFunction<bool(RE::BSScrapArray<Variable>&)> arguments{ [vm, ref, av](RE::BSScrapArray<Variable>& out) {
        RE::BSScrapArray<Variable> values{ 2 };
        PackRef(*vm, ref, RE::BSScript::GetVMTypeID<RE::TESObjectREFR>(), values[0]);
        PackRef(*vm, av, RE::BSScript::GetVMTypeID<RE::ActorValueInfo>(), values[1]);
        out = std::move(values);
        return true;
    } };
    vm->DispatchMethodCall(a_reg.script, RE::BSFixedString(a_reg.scriptName), kEvents[static_cast<std::uint32_t>(a_reg.kind)], arguments,
        RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>{});
}

// Starfield's OnQuestTimer* events go to every script on the quest; aiReason 0 = expired, 2 = script.
void SendQuestEvent(std::uint32_t a_quest, const char* a_event, std::int32_t a_reason)
{
    OnMainThread([a_quest, a_event, a_reason] {
        auto* vm = VM();
        auto* quest = RE::TESForm::GetFormByID<RE::TESQuest>(a_quest);
        if (!vm || !quest) return;
        const auto handle = vm->GetObjectHandlePolicy().GetHandleForObject(RE::BSScript::GetVMTypeID<RE::TESQuest>(), quest);
        const RE::BSTThreadScrapFunction<bool(RE::BSScrapArray<Variable>&)> arguments{ [a_reason](RE::BSScrapArray<Variable>& out) {
            RE::BSScrapArray<Variable> values{ 1 };
            values[0] = a_reason;
            out = std::move(values);
            return true;
        } };
        const RE::BSTThreadScrapFunction<bool(const RE::BSTSmartPointer<RE::BSScript::Object>&)> all{ [](const auto&) { return true; } };
        vm->SendEvent(handle, a_event, arguments, all, RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>{});
    });
}

// Main thread, four times a second while anything is registered: sample actor values, expire quest timers.
void Tick()
{
    tickQueued = false;
    if (!RE::PlayerCharacter::GetSingleton() || fusionui::fo4::menurefs::IsOpen("LoadingMenu")) return;
    std::vector<pure::AvRegistration> fired;
    std::vector<std::uint32_t> expired;
    {
        const std::scoped_lock guard(lock);
        for (const auto& [refID, avID] : avBook.Watched()) {
            auto* ref = RE::TESForm::GetFormByID<RE::TESObjectREFR>(refID);
            auto* av = RE::TESForm::GetFormByID<RE::ActorValueInfo>(avID);
            if (!ref || !av) continue;
            auto batch = avBook.Observe(refID, avID, ref->GetActorValue(*av));
            fired.insert(fired.end(), batch.begin(), batch.end());
        }
        expired = questTimers.Expire(GameHours());
    }
    for (const auto& reg : fired) DispatchAv(reg);
    for (const auto quest : expired) SendQuestEvent(quest, "OnQuestTimerEnd", 0);
}

void StartPoller()
{
    static std::once_flag once;
    std::call_once(once, [] {
        std::thread([] {
            for (;;) {
                std::this_thread::sleep_for(std::chrono::milliseconds(250));
                bool idle;
                {
                    const std::scoped_lock guard(lock);
                    idle = avBook.registrations.empty() && questTimers.timers.empty();
                }
                if (!idle && !tickQueued.exchange(true)) OnMainThread(Tick);
            }
        }).detach();
    });
}

// ---- co-save ----
void WriteBytes(const F4SE::SerializationInterface* a_intfc, std::uint32_t a_type, const std::string& a_bytes, const char* a_what)
{
    if (!a_bytes.empty() && !a_intfc->WriteRecord(a_type, kRecordVersion, a_bytes.data(), static_cast<std::uint32_t>(a_bytes.size()))) {
        spdlog::error("Fusion:Starfield: {} co-save write failed", a_what);
    }
}

std::optional<std::string> ReadBytes(const F4SE::SerializationInterface* a_intfc, std::uint32_t a_version, std::uint32_t a_length, const char* a_what)
{
    std::string bytes(a_length, '\0');
    if (a_version != kRecordVersion || a_intfc->ReadRecordData(bytes.data(), a_length) != a_length) {
        spdlog::error("Fusion:Starfield: {} record v{} ({} bytes) unreadable", a_what, a_version, a_length);
        return std::nullopt;
    }
    return bytes;
}
}

void Save(const F4SE::SerializationInterface* a_intfc)
{
    const std::scoped_lock guard(lock);
    WriteBytes(a_intfc, kAvEventRecord, pure::SaveAv(avBook), "actor-value event");
    WriteBytes(a_intfc, kQuestTimerRecord, pure::SaveTimers(questTimers), "quest timer");
    std::string values;
    for (const auto& [key, value] : locationValues) {
        pure::Put(values, key.first);
        pure::Put(values, key.second);
        pure::Put(values, value);
    }
    WriteBytes(a_intfc, kLocationValueRecord, values, "location value");
}

bool LoadRecord(const F4SE::SerializationInterface* a_intfc, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length)
{
    const auto form = [&](std::uint32_t a_saved) { return a_intfc->ResolveFormID(a_saved).value_or(0); };
    const auto handle = [&](std::uint64_t a_saved) { return a_intfc->ResolveHandle(a_saved).value_or(0); };
    switch (a_type) {
    case kAvEventRecord: {
        const auto bytes = ReadBytes(a_intfc, a_version, a_length, "actor-value event");
        const std::scoped_lock guard(lock);
        if (bytes && !pure::LoadAv(*bytes, handle, form, avBook)) spdlog::error("Fusion:Starfield: actor-value event record truncated");
        return true;
    }
    case kQuestTimerRecord: {
        const auto bytes = ReadBytes(a_intfc, a_version, a_length, "quest timer");
        const std::scoped_lock guard(lock);
        if (bytes && !pure::LoadTimers(*bytes, form, questTimers)) spdlog::error("Fusion:Starfield: quest timer record truncated");
        return true;
    }
    case kLocationValueRecord: {
        const auto bytes = ReadBytes(a_intfc, a_version, a_length, "location value");
        if (!bytes) return true;
        std::string_view in{ *bytes };
        const std::scoped_lock guard(lock);
        std::uint32_t location{}, av{};
        float value{};
        while (pure::Take(in, location) && pure::Take(in, av) && pure::Take(in, value)) {
            if (const auto l = form(location), a = form(av); l && a) locationValues[{ l, a }] = value;
        }
        return true;
    }
    default:
        return false;
    }
}

void Revert()
{
    const std::scoped_lock guard(lock);
    avBook = {};
    questTimers = {};
    locationValues.clear();
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    StartPoller();

    // ActiveMagicEffect / MagicEffect
    vm.BindNativeMethod(kScript, "GetResistanceValue", +[](Global, RE::ActiveEffect* a_effect) -> RE::ActorValueInfo* {
        const auto* item = a_effect ? a_effect->effect : nullptr;
        return item && item->effectSetting ? item->effectSetting->data.resistVariable : nullptr;
    });
    vm.BindNativeMethod(kScript, "GetAssociatedSkill", +[](Global, RE::EffectSetting* a_effect) -> RE::ActorValueInfo* {
        return a_effect ? a_effect->data.associatedSkill : nullptr;
    });

    // Actor / VoiceType
    vm.BindNativeMethod(kScript, "GetAllActorsInCombatWithMe", +[](Global, RE::Actor* a_actor) {
        std::vector<RE::Actor*> out;
        if (!a_actor) return out;
        ForEachLoadedActor([&](RE::Actor* other) {
            if (other != a_actor && other->currentCombatTarget.get().get() == a_actor) out.push_back(other);
        });
        return out;
    });
    vm.BindNativeMethod(kScript, "SheatheWeapon", +[](Global, RE::Actor* a_actor) {
        if (!a_actor) return;
        OnMainThread([handle = a_actor->GetHandle()] {
            if (const auto ref = handle.get()) {
                if (auto* actor = ref->As<RE::Actor>()) actor->DrawWeaponMagicHands(false);
            }
        });
    });
    vm.BindNativeMethod(kScript, "WornCoversBipedSlot", +[](Global, RE::Actor* a_actor, std::int32_t a_slot) {
        const auto index = skyrim::pure::BipedIndex(a_slot);
        const auto* biped = a_actor && index >= 0 ? a_actor->biped.get() : nullptr;
        return biped && biped->object[index].parent.object != nullptr;
    });
    vm.BindNativeMethod(kScript, "GetSex", +[](Global, RE::BGSVoiceType* a_voice) -> std::int32_t {
        if (!a_voice) return -1;
        return (a_voice->data.flags & 2) != 0 ? 1 : 0;  // VTYP DNAM flag 0x02: female
    });

    // Debug / Form
    vm.BindNativeMethod(kScript, "ExecuteConsole", +[](Global, std::string a_command) {
        if (a_command.empty()) return;
        OnMainThread([command = std::move(a_command)] { RE::Console::ExecuteCommand(command.c_str()); });
    });
    vm.BindNativeMethod(kScript, "GetFormEditorID", +[](Global, RE::TESForm* a_form) -> std::string { return fusionpapyrus::edid::Name(a_form); });

    // Game
    vm.BindNativeMethod(kScript, "AreHostileActorsNear", +[](Global) {
        auto* lists = RE::ProcessLists::GetSingleton();
        RE::BSScrapArray<RE::ActorHandle> hostiles;
        return lists && lists->AreHostileActorsNear(&hostiles);
    });
    vm.BindNativeMethod(kScript, "FindClosestLivingActor", +[](Global, float a_x, float a_y, float a_z, float a_radius) -> RE::Actor* {
        const RE::NiPoint3 center{ a_x, a_y, a_z };
        RE::Actor* best = nullptr;
        float bestDistance = 0.0f;
        for (auto* actor : LivingActorsInRadius(a_x, a_y, a_z, a_radius)) {
            const float distance = actor->GetPosition().GetDistance(center);
            if (!best || distance < bestDistance) best = actor, bestDistance = distance;
        }
        return best;
    });
    vm.BindNativeMethod(kScript, "FindRandomLivingActor", +[](Global, float a_x, float a_y, float a_z, float a_radius) -> RE::Actor* {
        const auto actors = LivingActorsInRadius(a_x, a_y, a_z, a_radius);
        if (actors.empty()) return nullptr;
        static std::mt19937 random{ std::random_device{}() };
        return actors[std::uniform_int_distribution<std::size_t>(0, actors.size() - 1)(random)];
    });
    vm.BindNativeMethod(kScript, "GetCameraHeadingAngle", +[](Global, RE::TESObjectREFR* a_target) -> float {
        auto* camera = RE::PlayerCamera::GetSingleton();
        const auto* root = camera ? camera->cameraRoot.get() : nullptr;
        if (!root || !a_target) return 0.0f;
        const auto& m = root->world.rotate.entry;  // column 1 of the world rotation is the camera's forward
        const auto& at = root->world.translate;
        const auto to = a_target->GetPosition();
        return pure::HeadingDelta(at.x, at.y, m[0].y, m[1].y, to.x, to.y);
    });
    vm.BindNativeMethod(kScript, "GetPlayerActiveQuests", +[](Global) {
        std::vector<RE::TESQuest*> out;
        auto* data = RE::TESDataHandler::GetSingleton();
        if (!data) return out;
        constexpr auto kEnabled = static_cast<std::uint16_t>(RE::QuestFlag::kEnabled);
        constexpr auto kDone = static_cast<std::uint16_t>(RE::QuestFlag::kCompleted) | static_cast<std::uint16_t>(RE::QuestFlag::kFailed);
        for (auto* quest : data->GetFormArray<RE::TESQuest>()) {
            if (!quest || (quest->data.flags & kEnabled) == 0 || (quest->data.flags & kDone) != 0) continue;
            // objective state 1: displayed, neither completed nor failed (the quest log's open objectives)
            if (std::ranges::any_of(quest->objectives, [](const auto* o) { return o && o->state == 1; })) out.push_back(quest);
        }
        return out;
    });
    vm.BindNativeMethod(kScript, "IsPlayerInDialogue", +[](Global) {
        const auto* topics = RE::MenuTopicManager::GetSingleton();
        return topics && topics->menuOpen;
    });
    vm.BindNativeMethod(kScript, "IsPlayerInMessageBox", +[](Global) {
        return fusionui::fo4::menurefs::IsOpen("MessageBoxMenu");
    });

    // Location
    vm.BindNativeMethod(kScript, "GetValue", +[](Global, RE::BGSLocation* a_location, RE::ActorValueInfo* a_av) {
        const std::scoped_lock guard(lock);
        const auto it = locationValues.find({ Id(a_location), Id(a_av) });
        return it == locationValues.end() ? 0.0f : it->second;
    });
    vm.BindNativeMethod(kScript, "SetValue", +[](Global, RE::BGSLocation* a_location, RE::ActorValueInfo* a_av, float a_value) {
        if (!a_location || !a_av) return;
        const std::scoped_lock guard(lock);
        locationValues[{ Id(a_location), Id(a_av) }] = a_value;
    });

    // ObjectReference
    vm.BindNativeMethod(kScript, "GetWeightInContainer", +[](Global, RE::TESObjectREFR* a_ref) {
        return a_ref ? a_ref->GetWeightInContainer() : 0.0f;
    });
    vm.BindNativeMethod(kScript, "IsInTrigger", +[](Global, RE::TESObjectREFR* a_trigger, RE::TESObjectREFR* a_ref) {
        return InTrigger(RefsInTrigger(a_trigger), a_ref);
    });
    vm.BindNativeMethod(kScript, "AreAllInTrigger", +[](Global, RE::TESObjectREFR* a_trigger, std::vector<RE::TESObjectREFR*> a_refs) {
        const auto inside = RefsInTrigger(a_trigger);
        return !a_refs.empty() && std::ranges::all_of(a_refs, [&](auto* ref) { return InTrigger(inside, ref); });
    });
    vm.BindNativeMethod(kScript, "AreAnyInTrigger", +[](Global, RE::TESObjectREFR* a_trigger, std::vector<RE::TESObjectREFR*> a_refs) {
        const auto inside = RefsInTrigger(a_trigger);
        return std::ranges::any_of(a_refs, [&](auto* ref) { return InTrigger(inside, ref); });
    });
    vm.BindNativeMethod(kScript, "GetAllRefsInTrigger", +[](Global, RE::TESObjectREFR* a_trigger) {
        std::vector<RE::TESObjectREFR*> out;
        for (const auto bits : RefsInTrigger(a_trigger)) {
            RE::ObjectRefHandle handle;
            std::memcpy(&handle, &bits, sizeof(bits));
            if (const auto ref = handle.get()) out.push_back(ref.get());
        }
        return out;
    });
    vm.BindNativeMethod(kScript, "InternalLockKey", +[](Global, RE::TESObjectREFR* a_ref) -> RE::TESForm* {
        const auto* lockData = a_ref ? a_ref->GetLock() : nullptr;
        return lockData ? reinterpret_cast<RE::TESForm*>(lockData->key) : nullptr;
    });

    // Quest timers
    vm.BindNativeMethod(kScript, "StartQuestTimer", +[](Global, RE::TESQuest* a_quest, float a_hours) {
        if (!a_quest) return;
        if (a_hours <= 0.0f) {
            spdlog::warn("Fusion:Starfield: StartQuestTimer on {:08X} needs a time (Fallout 4 quests store none)", Id(a_quest));
            return;
        }
        {
            const std::scoped_lock guard(lock);
            questTimers.Start(Id(a_quest), a_hours, GameHours());
        }
        SendQuestEvent(Id(a_quest), "OnQuestTimerStart", 2);
    });
    vm.BindNativeMethod(kScript, "StopQuestTimer", +[](Global, RE::TESQuest* a_quest) {
        bool stopped;
        {
            const std::scoped_lock guard(lock);
            stopped = questTimers.Stop(Id(a_quest));
        }
        if (stopped) SendQuestEvent(Id(a_quest), "OnQuestTimerEnd", 2);
    });
    vm.BindNativeMethod(kScript, "PauseQuestTimer", +[](Global, RE::TESQuest* a_quest, bool a_pause) {
        bool changed;
        {
            const std::scoped_lock guard(lock);
            changed = questTimers.Pause(Id(a_quest), a_pause, GameHours());
        }
        if (changed) SendQuestEvent(Id(a_quest), a_pause ? "OnQuestTimerPause" : "OnQuestTimerResume", 2);
    });
    vm.BindNativeMethod(kScript, "ModQuestTimer", +[](Global, RE::TESQuest* a_quest, float a_hours) {
        bool changed;
        {
            const std::scoped_lock guard(lock);
            changed = questTimers.Mod(Id(a_quest), a_hours);
        }
        if (changed) SendQuestEvent(Id(a_quest), "OnQuestTimerMod", 2);
    });
    vm.BindNativeMethod(kScript, "GetQuestTimeRemaining", +[](Global, RE::TESQuest* a_quest) {
        const std::scoped_lock guard(lock);
        return static_cast<float>(questTimers.Remaining(Id(a_quest), GameHours()));
    });
    vm.BindNativeMethod(kScript, "IsQuestTimerPaused", +[](Global, RE::TESQuest* a_quest) {
        const std::scoped_lock guard(lock);
        return questTimers.Paused(Id(a_quest));
    });

    // ScriptObject actor-value events (the script arrives as Var: CommonLibF4 cannot bind a ScriptObject parameter)
    vm.BindNativeMethod(kScript, "InternalActorValueEvent",
        +[](Global, const Variable* a_script, RE::TESObjectREFR* a_ref, RE::ActorValueInfo* a_av, std::int32_t a_kind, float a_compare, std::int32_t a_mode) {
            if (!a_script || !a_script->is<RE::BSScript::Object>() || a_kind < 0 || a_kind > 2) return;
            const auto script = RE::BSScript::get<RE::BSScript::Object>(*a_script);
            const auto* type = script ? script->GetTypeInfo() : nullptr;
            if (!type) return;
            pure::AvRegistration reg{ script->GetHandle(), type->GetName(), Id(a_ref), Id(a_av), static_cast<pure::AvKind>(a_kind), a_compare };
            const std::scoped_lock guard(lock);
            if (a_mode == 2) {
                avBook.RemoveAll(reg.script, reg.scriptName);
            } else if (a_mode == 0) {
                avBook.Remove(reg);
            } else if (reg.ref && reg.av) {
                avBook.Add(std::move(reg));
            }
        });

    spdlog::info("Fusion:Starfield natives bound");
    return true;
}
}
