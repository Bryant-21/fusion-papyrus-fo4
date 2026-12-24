#include "pch.h"

#include "GameIDs.h"
#include "GeckOblivion.h"
#include "GeckOblivionPure.h"
#include "Geck.h"

#include "fusionframework/CoSave.h"

#include <array>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

// Fusion:Geck's Oblivion natives. Bound non-tasklet: they run on the main thread.
namespace fusionpapyrus::geck::oblivion {
namespace {
using Global = std::monostate;
constexpr std::uint32_t kRecordVersion = 1;
constexpr std::uint32_t kStealRecord = 'PFST';
constexpr std::uint32_t kGateRecord = 'OBGT';
// FACT DATA "Track Crime".
constexpr std::uint32_t kTrackCrime = 1u << 6;

// ---- Crime: TES4's single bounty over FO4's crime factions ------------------------------------------------------

std::vector<RE::TESFaction*> CrimeFactions()
{
    std::vector<RE::TESFaction*> factions;
    auto* data = RE::TESDataHandler::GetSingleton();
    if (!data) return factions;
    for (auto* faction : data->GetFormArray<RE::TESFaction>()) {
        if (faction && (faction->data.flags & kTrackCrime)) factions.push_back(faction);
    }
    return factions;
}

std::vector<std::uint32_t> CrimeGold(RE::Actor* a_actor, const std::vector<RE::TESFaction*>& a_factions)
{
    std::vector<std::uint32_t> gold;
    for (const auto* faction : a_factions) gold.push_back(a_actor->GetCrimeGoldValue(faction));
    return gold;
}

std::int32_t GetCrimeGold(Global, RE::Actor* a_actor)
{
    if (!a_actor) return 0;
    return static_cast<std::int32_t>(pure::Bounty(CrimeGold(a_actor, CrimeFactions())));
}

void ModCrimeGold(Global, RE::Actor* a_actor, std::int32_t a_amount)
{
    if (!a_actor) return;
    for (auto* faction : CrimeFactions()) a_actor->ModCrimeGoldValue(faction, false, a_amount);
}

void SetCrimeGold(Global, RE::Actor* a_actor, std::int32_t a_amount)
{
    if (!a_actor) return;
    for (auto* faction : CrimeFactions()) {
        a_actor->SetCrimeGoldValue(faction, true, 0);
        a_actor->SetCrimeGoldValue(faction, false, static_cast<std::uint32_t>(std::max(a_amount, 0)));
    }
}

// TES4 PayFine takes the stolen items, PayFineThief leaves them; neither moves the player.
void PayFine(Global, bool a_removeStolenItems)
{
    auto* player = RE::PlayerCharacter::GetSingleton();
    if (!player) return;
    for (auto* faction : CrimeFactions()) {
        if (player->GetCrimeGoldValue(faction) > 0) player->PayFine(faction, false, a_removeStolenItems);
    }
}

void GoToJail(Global)
{
    auto* player = RE::PlayerCharacter::GetSingleton();
    if (!player) return;
    const auto factions = CrimeFactions();
    if (const auto jail = pure::JailFaction(CrimeGold(player, factions))) player->GoToPrison(factions[*jail], true, true);
}

bool IsPlayerInJail(Global)
{
    const auto* player = RE::PlayerCharacter::GetSingleton();
    return player && player->currentPrisonFaction;
}

// Script::GetCrimeKnownFunction: ProcessLists::IsCrimeinGlobalCrimeList(lists, victim, criminal, knower, type, item, 0).
// TES4 and FO4 crime types agree for 0 steal, 1 pickpocket, 2 trespass, 3 attack, 4 murder.
bool GetCrimeKnown(Global, RE::Actor* a_knower, std::int32_t a_type, RE::Actor* a_criminal, RE::Actor* a_victim)
{
    auto* lists = RE::ProcessLists::GetSingleton();
    if (!lists || !a_knower || !a_criminal || !a_victim) return false;
    using IsCrimeKnown_t = bool (*)(RE::ProcessLists*, RE::Actor*, RE::Actor*, RE::Actor*, std::int32_t, RE::TESForm*, std::uint32_t);
    static REL::Relocation<IsCrimeKnown_t> isCrimeKnown{ ids::IsCrimeInGlobalCrimeList };
    return isCrimeKnown(lists, a_victim, a_criminal, a_knower, a_type, nullptr, 0);
}

std::int32_t GetAmountSoldStolen(Global)
{
    const auto* player = RE::PlayerCharacter::GetSingleton();
    return player ? player->amountStolenSold : 0;
}

// FO4 dropped the PC steal flags of TES4 factions (it kept murder and attack); scripts set and read them here.
std::mutex stealLock;
std::unordered_set<RE::TESFormID> stealFactions;

bool GetPCFactionSteal(Global, RE::TESFaction* a_faction)
{
    const std::scoped_lock guard(stealLock);
    return a_faction && stealFactions.contains(a_faction->GetFormID());
}

void SetPCFactionSteal(Global, RE::TESFaction* a_faction, bool a_stole)
{
    if (!a_faction) return;
    const std::scoped_lock guard(stealLock);
    if (a_stole) stealFactions.insert(a_faction->GetFormID());
    else stealFactions.erase(a_faction->GetFormID());
}

// ---- Vampires: FO4 keeps TES4's vampire-feed machinery on Actor ---------------------------------------------------

// TES4 HasVampireFed reads and clears the fed flag a finished feed package sets.
bool HasVampireFed(Global, RE::Actor* a_actor)
{
    if (!a_actor || !a_actor->GetVampireFeed()) return false;
    a_actor->SetVampireFeed(false);
    return true;
}

// The feed package needs the sleeper's bed, as TES4 VampireFeed only feeds on someone asleep in one.
void VampireFeed(Global, RE::Actor* a_vampire, RE::Actor* a_target)
{
    if (!a_vampire || !a_target) return;
    auto bed = a_target->currentProcess ? a_target->currentProcess->GetOccupiedFurniture().get() : nullptr;
    a_vampire->InitiateVampireFeedPackage(a_target, bed.get());
}

// ---- Presentation -----------------------------------------------------------------------------------------------

void ShowDialogSubtitles(Global, bool a_show)
{
    if (auto* setting = RE::GetINISetting("bDialogueSubtitles:Interface")) setting->SetBinary(a_show);
    else spdlog::warn("Fusion:Geck: no bDialogueSubtitles:Interface setting");
}

// ---- Say: TES4 returns how long the line takes ------------------------------------------------------------------

float GameSettingFloat(std::string_view a_name)
{
    auto* settings = RE::GameSettingCollection::GetSingleton();
    const auto* setting = settings ? settings->GetSetting(a_name) : nullptr;
    return setting ? setting->GetFloat() : 0.0F;
}

// Opened as the audio manager opens a voice: from the "sound\" part on, with each audio extension.
pure::VoiceFile ReadVoiceFile(const char* a_path)
{
    const auto stem = pure::VoiceStem(a_path ? a_path : "");
    if (stem.empty()) return {};
    for (const std::string_view extension : { "fuz", "xwm", "wav" }) {
        RE::BSResourceNiBinaryStream stream{ (stem + std::string(extension)).c_str() };
        if (!stream) continue;
        std::vector<std::byte> bytes;
        std::array<std::byte, 0x4000> chunk{};
        while (const auto read = stream.binary_read(chunk.data(), chunk.size())) bytes.insert(bytes.end(), chunk.begin(), chunk.begin() + static_cast<std::ptrdiff_t>(read));
        auto voice = pure::ParseVoiceFile(bytes);
        if (extension != "fuz") voice.lip = static_cast<bool>(RE::BSResourceNiBinaryStream{ (stem + "lip").c_str() });
        return voice;
    }
    return {};
}

// FO4 learns a voice's length only when its sound has loaded, after Say returns, so the speaker's remaining responses
// are timed from their voice files by the engine's voice-timer rules (pure::ActorResponseSeconds). Papyrus Say has put
// the line on the speaker by now: an actor's greet topic, any other reference's ExtraSayToTopicInfo. 0 when the speaker
// is not saying a_topic (the engine dropped the line or ran it silently).
float SpokenLineSeconds(Global, RE::TESObjectREFR* a_speaker, RE::TESTopic* a_topic)
{
    if (!a_speaker || !a_topic) return 0.0F;
    auto* actor = a_speaker->As<RE::Actor>();
    const RE::DialogueItem* item = nullptr;
    if (actor) {
        const auto* high = actor->currentProcess ? actor->currentProcess->high : nullptr;
        item = high ? high->greetTopic : nullptr;
    } else if (a_speaker->extraList) {
        using GetItem_t = RE::DialogueItem* (*)(RE::ExtraDataList*);
        static REL::Relocation<GetItem_t> getItem{ ids::GetExtraSayToTopicDialogueItem };
        item = getItem(a_speaker->extraList.get());
    }
    if (!item || item->topic != a_topic) return 0.0F;
    float seconds = 0.0F;
    const auto first = item->currentResponse == static_cast<std::uint32_t>(-1) ? 0 : item->currentResponse;
    for (auto i = first; i < item->responses.size(); ++i) {
        const auto* response = item->responses[i];
        if (!response) continue;
        const auto voice = ReadVoiceFile(response->voice.c_str());
        seconds += actor ? pure::ActorResponseSeconds(voice.milliseconds, response->soundLip && voice.lip, response->text.length(),
                               GameSettingFloat("fSpeechDelay"), GameSettingFloat("fAIDefaultSpeechMult"))
                         : pure::ReferenceResponseSeconds(voice.milliseconds, GameSettingFloat("fGameplayVoiceFilePadding"));
    }
    return seconds;
}

// ---- Positioning ------------------------------------------------------------------------------------------------

// A reference to MoveTo before SetPosition when PositionCell / PositionWorld targets another cell or worldspace:
// the first reference of the interior cell, or of the worldspace's persistent cell.
RE::TESObjectREFR* SpaceAnchor(Global, RE::TESForm* a_space)
{
    RE::TESObjectCELL* cell = a_space ? a_space->As<RE::TESObjectCELL>() : nullptr;
    if (auto* world = a_space && !cell ? a_space->As<RE::TESWorldSpace>() : nullptr) cell = world->persistentCell;
    if (!cell) return nullptr;
    for (const auto& ref : cell->references) {
        if (ref && !ref->IsDeleted()) return ref.get();
    }
    return nullptr;
}

// ---- Oblivion gates ---------------------------------------------------------------------------------------------

std::mutex gateLock;
std::optional<pure::GateEntry> gateEntry;

RE::TESWorldSpace* WorldOf(const RE::TESObjectREFR* a_ref)
{
    const auto* cell = a_ref ? a_ref->GetParentCell() : nullptr;
    return cell && cell->IsExterior() ? cell->worldSpace : nullptr;
}

// TES4 returns the player to where he entered Oblivion: the last door he took from one worldspace's exterior to
// another's. Oblivion planes are worldspaces; tower doors lead to interiors and do not count.
class DoorSink final : public RE::BSTEventSink<RE::TESActivateEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESActivateEvent& a_event, RE::BSTEventSource<RE::TESActivateEvent>*) override
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        const auto* door = a_event.objectActivated.get();
        if (!player || a_event.actionRef.get() != player || !door || !door->extraList) return RE::BSEventNotifyControl::kContinue;
        const auto* teleport = door->extraList->GetByType<RE::ExtraTeleport>();
        const auto destination = teleport && teleport->teleportData ? teleport->teleportData->linkedDoor.get() : nullptr;
        const auto* from = WorldOf(door);
        const auto* to = WorldOf(destination.get());
        if (from && to && from != to) {
            const auto position = player->GetPosition();
            const std::scoped_lock guard(gateLock);
            gateEntry = pure::GateEntry{ door->GetFormID(), position.x, position.y, position.z, player->data.angle.z };
        }
        return RE::BSEventNotifyControl::kContinue;
    }
};

RE::TESObjectREFR* GetOblivionGateEntryDoor(Global)
{
    const std::scoped_lock guard(gateLock);
    auto* form = gateEntry ? RE::TESForm::GetFormByID(gateEntry->door) : nullptr;
    return form ? form->As<RE::TESObjectREFR>() : nullptr;
}

// x, y, z and the heading (degrees) where the player stood at the gate, or empty.
std::vector<float> GetOblivionGateEntryPosition(Global)
{
    const std::scoped_lock guard(gateLock);
    if (!gateEntry) return {};
    return { gateEntry->x, gateEntry->y, gateEntry->z, gateEntry->angleZ * 57.29578F };
}

void ClearOblivionGateEntry(Global)
{
    const std::scoped_lock guard(gateLock);
    gateEntry.reset();
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    vm.BindNativeMethod(kScript, "GetCrimeGold", GetCrimeGold, false, false);
    vm.BindNativeMethod(kScript, "ModCrimeGold", ModCrimeGold, false, false);
    vm.BindNativeMethod(kScript, "SetCrimeGold", SetCrimeGold, false, false);
    vm.BindNativeMethod(kScript, "PayFine", PayFine, false, false);
    vm.BindNativeMethod(kScript, "GoToJail", GoToJail, false, false);
    vm.BindNativeMethod(kScript, "IsPlayerInJail", IsPlayerInJail, false, false);
    vm.BindNativeMethod(kScript, "GetCrimeKnown", GetCrimeKnown, false, false);
    vm.BindNativeMethod(kScript, "GetAmountSoldStolen", GetAmountSoldStolen, false, false);
    vm.BindNativeMethod(kScript, "GetPCFactionSteal", GetPCFactionSteal, true, false);
    vm.BindNativeMethod(kScript, "SetPCFactionSteal", SetPCFactionSteal, true, false);
    vm.BindNativeMethod(kScript, "HasVampireFed", HasVampireFed, false, false);
    vm.BindNativeMethod(kScript, "VampireFeed", VampireFeed, false, false);
    vm.BindNativeMethod(kScript, "ShowDialogSubtitles", ShowDialogSubtitles, false, false);
    vm.BindNativeMethod(kScript, "SpokenLineSeconds", SpokenLineSeconds, false, false);
    vm.BindNativeMethod(kScript, "SpaceAnchor", SpaceAnchor, false, false);
    vm.BindNativeMethod(kScript, "GetOblivionGateEntryDoor", GetOblivionGateEntryDoor, true, false);
    vm.BindNativeMethod(kScript, "GetOblivionGateEntryPosition", GetOblivionGateEntryPosition, true, false);
    vm.BindNativeMethod(kScript, "ClearOblivionGateEntry", ClearOblivionGateEntry, true, false);
    spdlog::info("Fusion:Geck Oblivion natives bound");
    return true;
}

void Revert()
{
    {
        const std::scoped_lock guard(stealLock);
        stealFactions.clear();
    }
    const std::scoped_lock guard(gateLock);
    gateEntry.reset();
}

void Save(const F4SE::SerializationInterface* a_serialization)
{
    {
        const std::scoped_lock guard(stealLock);
        const std::vector<RE::TESFormID> ids(stealFactions.begin(), stealFactions.end());
        if (!ids.empty() && !a_serialization->WriteRecord(kStealRecord, kRecordVersion, ids.data(), static_cast<std::uint32_t>(ids.size() * sizeof(RE::TESFormID)))) {
            spdlog::error("Fusion:Geck: PC faction steal co-save write failed");
        }
    }
    const std::scoped_lock guard(gateLock);
    if (gateEntry && !a_serialization->WriteRecord(kGateRecord, kRecordVersion, &*gateEntry, sizeof(pure::GateEntry))) {
        spdlog::error("Fusion:Geck: Oblivion gate co-save write failed");
    }
}

bool LoadRecord(const F4SE::SerializationInterface* a_serialization, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length)
{
    switch (a_type) {
    case kStealRecord: {
        if (a_version != kRecordVersion || a_length % sizeof(RE::TESFormID) != 0) {
            spdlog::error("Fusion:Geck: PC faction steal record v{} ({} bytes) unreadable", a_version, a_length);
            return true;
        }
        std::vector<RE::TESFormID> ids(a_length / sizeof(RE::TESFormID));
        if (a_serialization->ReadRecordData(ids.data(), a_length) != a_length) return true;
        const std::scoped_lock guard(stealLock);
        for (const auto saved : ids) {
            if (const auto resolved = a_serialization->ResolveFormID(saved)) stealFactions.insert(*resolved);
        }
        return true;
    }
    case kGateRecord: {
        pure::GateEntry loaded{};
        if (a_version != kRecordVersion || a_length != sizeof(loaded) || a_serialization->ReadRecordData(&loaded, sizeof(loaded)) != sizeof(loaded)) {
            spdlog::error("Fusion:Geck: Oblivion gate record v{} ({} bytes) unreadable", a_version, a_length);
            return true;
        }
        if (const auto resolved = a_serialization->ResolveFormID(loaded.door)) {
            loaded.door = *resolved;
            const std::scoped_lock guard(gateLock);
            gateEntry = loaded;
        }
        return true;
    }
    default:
        return false;
    }
}

}

void OnGameDataReady()
{
    static DoorSink sink;
    if (auto* source = RE::TESActivateEvent::GetEventSource()) source->RegisterSink(&sink);
    else spdlog::error("Fusion:Geck: no activate event source; CloseCurrentOblivionGate cannot find the gate");
}

void Load()
{
    const auto* papyrus = F4SE::GetPapyrusInterface();
    if (!papyrus || !papyrus->Register(Register)) spdlog::error("Papyrus registration failed; Fusion:Geck Oblivion natives unavailable");
    fusionframework::cosave::Add({ Save, LoadRecord, Revert });
}
}
