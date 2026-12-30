#include "pch.h"

#include "Skyrim.h"
#include "SkyrimPure.h"
#include "GameIDs.h"
#include "fusionframework/Config.h"
#include "fusionframework/tes/ProgressionAPI.h"

#include <REX/W32/OLE32.h>
#include <REX/W32/SHELL32.h>

#include <array>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <set>
#include <sstream>

namespace fusionpapyrus::skyrim {
namespace {
using Global = std::monostate;
using RE::BSScript::Variable;
using Object = RE::BSScript::Object;
using ObjectPtr = RE::BSTSmartPointer<Object>;
using UserFlag = RE::UserEvents::USER_EVENT_FLAG;
using OtherFlag = RE::OtherInputEvents::OTHER_EVENT_FLAG;
constexpr auto kSender = RE::UserEvents::SENDER_ID::kScript;
constexpr std::uint32_t kRecordVersion = 1;

std::mutex lock;
pure::ShoutBook book;
pure::PlayerControls controls;
pure::UpdateBook updates;
std::set<pure::LosKey> los;
std::set<std::uint64_t> trackedStats;  // handles registered for every tracked stat (Skyrim's argument-free form)

struct Recovery
{
    float seconds{};
    std::uint32_t startVMms{};
};
std::map<RE::TESFormID, Recovery> recovery;
float (*providerGetRecovery)(RE::Actor*){};
void (*providerSetRecovery)(RE::Actor*, float){};

RE::BSTSmartPointer<RE::BSInputEnableLayer> controlLayer;

RE::TESFormID Id(const RE::TESForm* a_form) { return a_form ? a_form->GetFormID() : 0; }

RE::BSScript::IVirtualMachine* VM()
{
    const auto* game = RE::GameVM::GetSingleton();
    return game ? game->GetVM().get() : nullptr;
}

// GameVM::GetCurrentVMTime: the clock Fallout 4's script timers run on (menu time excluded).
std::uint32_t VMTimeMs()
{
    static REL::Relocation<std::uint32_t (*)(RE::GameVM*)> currentVMTime{ ids::GetCurrentVMTime };
    auto* game = RE::GameVM::GetSingleton();
    return game ? currentVMTime(game) : 0;
}

ObjectPtr ObjectOf(const Variable* a_var)
{
    if (!a_var || !a_var->is<Object>()) return {};
    return RE::BSScript::get<Object>(*a_var);
}

// The VM handle of the form, alias or effect a script object is bound to; 0 for an unbound object.
std::uint64_t HandleOf(const ObjectPtr& a_object)
{
    auto* vm = VM();
    if (!vm || !a_object) return 0;
    const auto handle = a_object->GetHandle();
    return handle == vm->GetObjectHandlePolicy().EmptyHandle() ? 0 : handle;
}

// Every script bound to a handle: Skyrim sends update and LOS events to all of them.
std::vector<ObjectPtr> BoundObjects(std::uint64_t a_handle)
{
    std::vector<ObjectPtr> out;
    auto* vm = VM();
    if (!vm || !a_handle) return out;
    const RE::BSTThreadScrapFunction<RE::BSContainer::ForEachResult(Object*)> collect{ [&](Object* a_object) {
        if (a_object) out.emplace_back(a_object);
        return RE::BSContainer::ForEachResult::kContinue;
    } };
    vm->ForEachBoundObject(a_handle, collect);
    return out;
}

std::uint64_t FormHandle(RE::TESForm* a_form)
{
    auto* vm = VM();
    return vm && a_form ? vm->GetObjectHandlePolicy().GetHandleForObject(static_cast<std::uint32_t>(a_form->GetFormType()), a_form) : 0;
}

// ---- actor values --------------------------------------------------------------------------------------------------

RE::ActorValueInfo* FindActorValue(const RE::BSFixedString& a_name)
{
    if (auto* value = RE::TESForm::GetFormByEditorID<RE::ActorValueInfo>(a_name)) return value;
    // Plugin actor values (the converted Skyrim ones) keep their editor ID on the form, not always in the lookup map.
    if (auto* data = RE::TESDataHandler::GetSingleton()) {
        for (auto* value : data->GetFormArray<RE::ActorValueInfo>()) {
            // GetFormEditorID, not CommonLib's AVIF formEditorID member: that is the AE offset (0x88); OG keeps it at 0x68.
            const char* editorID = value ? value->GetFormEditorID() : nullptr;
            if (editorID && _stricmp(editorID, a_name.c_str()) == 0) return value;
        }
    }
    return nullptr;
}

RE::ActorValueInfo* ActorValueByName(Global, RE::BSFixedString a_name)
{
    if (a_name.empty()) return nullptr;
    if (auto* value = FindActorValue(a_name)) return value;
    // Skyrim's AVIF records are named AV<name> (AVDragonSouls); its scripts use the bare name ("DragonSouls").
    if (auto* value = FindActorValue(RE::BSFixedString(std::string("AV") + a_name.c_str()))) return value;
    static std::set<std::string> warned;
    const std::scoped_lock guard(lock);
    if (warned.insert(a_name.c_str()).second) spdlog::warn("Fusion:Skyrim: no Fallout 4 actor value named '{}'", a_name.c_str());
    return nullptr;
}

// Through FusionFramework's active progression ruleset; without one, what
// Game.IncrementSkill(av, aiCount) does.
void IncrementSkill(Global, RE::BSFixedString a_name, std::int32_t a_count)
{
    auto* value = ActorValueByName({}, a_name);
    if (!value || a_count <= 0) return;
    if (const auto* engine = fusionframework::tes::FindProgression(); engine && engine->activeOwner()) {
        if (engine->incrementSkill(value, static_cast<std::uint32_t>(a_count))) return;
        spdlog::warn("Fusion:Skyrim: IncrementSkill({}, {}) is not a skill of the {} ruleset", a_name.c_str(), a_count, engine->activeOwner());
    }
    using func_t = void (*)(RE::PlayerCharacter*, const RE::ActorValueInfo*, std::uint32_t);
    static REL::Relocation<func_t> func{ ids::PlayerIncrementSkill };
    if (auto* player = RE::PlayerCharacter::GetSingleton()) func(player, value, static_cast<std::uint32_t>(a_count));
}

float SunAxis(int a_axis)
{
    const auto* sky = RE::Sky::GetSingleton();
    const auto* sun = sky ? sky->sun : nullptr;
    const auto* node = sun ? sun->sunBaseNode.get() : nullptr;
    if (!node) return 0.0f;
    const auto& at = node->world.translate;
    return a_axis == 0 ? at.x : a_axis == 1 ? at.y : at.z;
}

// ---- player controls -----------------------------------------------------------------------------------------------

// Skyrim's controls are one global state, so one plugin-owned layer carries them (Fallout 4 ANDs every layer).
void ApplyControls(const pure::ControlBits& a_disabled)
{
    auto* manager = RE::BSInputEnableManager::GetSingleton();
    if (!manager) return;
    if (!controlLayer && (!manager->AllocateNewLayer(controlLayer, "Fusion:Skyrim") || !controlLayer)) {
        spdlog::error("Fusion:Skyrim: no input enable layer; player controls unchanged");
        return;
    }
    const auto id = controlLayer->layerID;
    const auto enabledUser = pure::kManagedControls.user & ~a_disabled.user;
    const auto enabledOther = pure::kManagedControls.other & ~a_disabled.other;
    if (enabledUser) manager->EnableUserEvent(id, static_cast<UserFlag>(enabledUser), true, kSender);
    if (a_disabled.user) manager->EnableUserEvent(id, static_cast<UserFlag>(a_disabled.user), false, kSender);
    if (enabledOther) manager->EnableOtherEvent(id, static_cast<OtherFlag>(enabledOther), true, kSender);
    if (a_disabled.other) manager->EnableOtherEvent(id, static_cast<OtherFlag>(a_disabled.other), false, kSender);
}

void SetPlayerControls(bool a_disable, bool a_movement, bool a_fighting, bool a_camSwitch, bool a_looking, bool a_sneaking, bool a_menu,
    bool a_activate, bool a_journalTabs, std::int32_t a_povType)
{
    const auto bits = pure::SkyrimControls(a_movement, a_fighting, a_looking, a_sneaking, a_menu, a_activate, a_journalTabs);
    pure::ControlBits effective;
    {
        const std::scoped_lock guard(lock);
        if (a_disable) controls.Disable(bits, a_camSwitch, a_povType);
        else controls.Enable(bits, a_camSwitch, a_povType);
        effective = controls.Effective();
    }
    ApplyControls(effective);
}

// ---- updates and line of sight -------------------------------------------------------------------------------------

void* Handler(REL::ID a_slot)
{
    const REL::Relocation<void**> slot{ a_slot };
    return *slot;
}

void StartTimer(const ObjectPtr& a_object, std::uint32_t a_id, float a_interval)
{
    using start_t = void (*)(void*, float, std::uint32_t, const ObjectPtr&);
    static REL::Relocation<start_t> start{ ids::TimerStart };
    static REL::Relocation<start_t> startGameTime{ ids::TimerStartGameTime };
    const bool gameTime = a_id == pure::kSingleGameUpdate || a_id == pure::kRepeatGameUpdate;
    if (auto* handler = Handler(ids::TimerEventHandler)) (gameTime ? startGameTime : start)(handler, a_interval, a_id, a_object);
}

void CancelTimer(const ObjectPtr& a_object, std::uint32_t a_id)
{
    using cancel_t = void (*)(void*, std::uint32_t, const ObjectPtr&);
    static REL::Relocation<cancel_t> cancel{ ids::TimerCancel };
    static REL::Relocation<cancel_t> cancelGameTime{ ids::TimerCancelGameTime };
    const bool gameTime = a_id == pure::kSingleGameUpdate || a_id == pure::kRepeatGameUpdate;
    if (auto* handler = Handler(ids::TimerEventHandler)) (gameTime ? cancelGameTime : cancel)(handler, a_id, a_object);
}

void RegisterForUpdate(const Variable* a_self, std::uint32_t a_id, float a_interval)
{
    const auto handle = HandleOf(ObjectOf(a_self));
    if (!handle) return;
    if (a_id == pure::kRepeatUpdate || a_id == pure::kRepeatGameUpdate) {
        const std::scoped_lock guard(lock);
        updates.Set(handle, a_id == pure::kRepeatGameUpdate, a_interval);
    }
    for (const auto& object : BoundObjects(handle)) StartTimer(object, a_id, a_interval);
}

void UnregisterForUpdate(const Variable* a_self, bool a_gameTime)
{
    const auto handle = HandleOf(ObjectOf(a_self));
    if (!handle) return;
    {
        const std::scoped_lock guard(lock);
        updates.Clear(handle, a_gameTime);
    }
    for (const auto& object : BoundObjects(handle)) {
        CancelTimer(object, a_gameTime ? pure::kSingleGameUpdate : pure::kSingleUpdate);
        CancelTimer(object, a_gameTime ? pure::kRepeatGameUpdate : pure::kRepeatUpdate);
    }
}

enum class Los { kGain, kLost, kUnregister };

void LosCall(Los a_call, const ObjectPtr& a_object, std::uint64_t a_viewer, std::uint64_t a_target)
{
    using los_t = void (*)(void*, const ObjectPtr&, std::uint64_t, std::uint64_t);
    static REL::Relocation<los_t> gain{ ids::LOSRegisterGain };
    static REL::Relocation<los_t> lost{ ids::LOSRegisterLost };
    static REL::Relocation<los_t> unregister{ ids::LOSUnregister };
    auto* handler = Handler(ids::LOSEventHandler);
    if (!handler) return;
    if (a_call == Los::kGain) gain(handler, a_object, a_viewer, a_target);
    else if (a_call == Los::kLost) lost(handler, a_object, a_viewer, a_target);
    else unregister(handler, a_object, a_viewer, a_target);
}

void LosAll(const Variable* a_self, RE::TESObjectREFR* a_viewer, RE::TESObjectREFR* a_target, std::initializer_list<Los> a_calls)
{
    const auto handle = HandleOf(ObjectOf(a_self));
    const auto viewer = FormHandle(a_viewer);
    const auto target = FormHandle(a_target);
    if (!handle || !viewer || !target) return;
    for (const auto& object : BoundObjects(handle)) {
        for (const auto call : a_calls) LosCall(call, object, viewer, target);
    }
}

// ---- tracked stats -------------------------------------------------------------------------------------------------

class TrackedStatsSink final : public RE::BSTEventSink<RE::TESTrackedStatsEvent>
{
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESTrackedStatsEvent& a_event, RE::BSTEventSource<RE::TESTrackedStatsEvent>*) override
    {
        std::vector<std::uint64_t> handles;
        {
            const std::scoped_lock guard(lock);
            handles.assign(trackedStats.begin(), trackedStats.end());
        }
        auto* vm = VM();
        if (handles.empty() || !vm) return RE::BSEventNotifyControl::kContinue;
        const RE::BSFixedString stat = a_event.stat;
        const auto value = a_event.value;
        const RE::BSTThreadScrapFunction<bool(RE::BSScrapArray<Variable>&)> arguments{ [stat, value](RE::BSScrapArray<Variable>& out) {
            RE::BSScrapArray<Variable> values{ 2 };
            values[0] = stat;
            values[1] = value;
            out = std::move(values);
            return true;
        } };
        const RE::BSTThreadScrapFunction<bool(const ObjectPtr&)> all{ [](const auto&) { return true; } };
        for (const auto handle : handles) vm->SendEvent(handle, "OnTrackedStatsEvent", arguments, all, RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>{});
        return RE::BSEventNotifyControl::kContinue;
    }
};

// ---- achievements --------------------------------------------------------------------------------------------------

// The account-wide store Skyrim's platform achievements stand in for: My Games/Fallout4/F4SE.
std::filesystem::path AchievementFile()
{
    wchar_t* documents = nullptr;
    const auto result = REX::W32::SHGetKnownFolderPath(REX::W32::FOLDERID_Documents, REX::W32::KF_FLAG_DEFAULT, nullptr, &documents);
    std::filesystem::path path = result == 0 && documents ? documents : L"";
    if (documents) REX::W32::CoTaskMemFree(documents);
    if (path.empty()) return {};
    return path / "My Games" / F4SE::GetSaveFolderName() / "F4SE" / "FusionPapyrus_SkyrimAchievements.txt";
}

void AddAchievement(Global, std::int32_t a_id)
{
    const auto file = AchievementFile();
    if (file.empty()) return spdlog::error("Fusion:Skyrim: achievement {} not kept, no Documents folder", a_id);
    const std::scoped_lock guard(lock);
    std::stringstream text;
    if (std::ifstream in{ file }) text << in.rdbuf();
    if (pure::ParseAchievements(text.str()).contains(a_id)) return;
    std::ofstream out{ file, std::ios::app };
    out << a_id << '\n';
    if (out) spdlog::info("Fusion:Skyrim: achievement {} unlocked", a_id);
    else spdlog::error("Fusion:Skyrim: achievement {} not written to {}", a_id, fusionframework::config::Utf8(file));
}

// ---- co-save -------------------------------------------------------------------------------------------------------

template <class T>
void Write(const F4SE::SerializationInterface* a_intfc, std::uint32_t a_type, const std::vector<T>& a_rows, const char* a_what)
{
    if (!a_rows.empty() && !a_intfc->WriteRecord(a_type, kRecordVersion, a_rows.data(), static_cast<std::uint32_t>(a_rows.size() * sizeof(T)))) {
        spdlog::error("Fusion:Skyrim: {} co-save write failed", a_what);
    }
}

void WriteBytes(const F4SE::SerializationInterface* a_intfc, std::uint32_t a_type, const std::string& a_bytes, const char* a_what)
{
    if (!a_bytes.empty() && !a_intfc->WriteRecord(a_type, kRecordVersion, a_bytes.data(), static_cast<std::uint32_t>(a_bytes.size()))) {
        spdlog::error("Fusion:Skyrim: {} co-save write failed", a_what);
    }
}

template <class T>
std::vector<T> Read(const F4SE::SerializationInterface* a_intfc, std::uint32_t a_version, std::uint32_t a_length, const char* a_what)
{
    if (a_version != kRecordVersion || a_length % sizeof(T) != 0) {
        spdlog::error("Fusion:Skyrim: {} record v{} ({} bytes) unreadable", a_what, a_version, a_length);
        return {};
    }
    std::vector<T> rows(a_length / sizeof(T));
    if (a_intfc->ReadRecordData(rows.data(), a_length) != a_length) return {};
    return rows;
}

std::optional<std::string> ReadBytes(const F4SE::SerializationInterface* a_intfc, std::uint32_t a_version, std::uint32_t a_length, const char* a_what)
{
    std::string bytes(a_length, '\0');
    if (a_version != kRecordVersion || a_intfc->ReadRecordData(bytes.data(), a_length) != a_length) {
        spdlog::error("Fusion:Skyrim: {} record v{} ({} bytes) unreadable", a_what, a_version, a_length);
        return std::nullopt;
    }
    return bytes;
}
}

void Save(const F4SE::SerializationInterface* a_intfc)
{
    const auto now = VMTimeMs();
    const std::scoped_lock guard(lock);
    Write(a_intfc, kWordRecord, book.WordRows(), "word");
    Write(a_intfc, kShoutRecord, book.ShoutRows(), "shout");
    std::vector<std::pair<std::uint32_t, float>> cooldowns;
    for (const auto& [actor, left] : recovery) {
        const auto seconds = pure::RecoveryLeft(left.seconds, static_cast<float>(now - left.startVMms) / 1000.0f);
        if (seconds > 0.0f) cooldowns.emplace_back(actor, seconds);
    }
    Write(a_intfc, kRecoveryRecord, cooldowns, "shout cooldown");
    if (controls.Row() != std::array<std::uint32_t, 3>{}) Write(a_intfc, kControlsRecord, std::vector{ controls.Row() }, "player controls");
    WriteBytes(a_intfc, kUpdateRecord, pure::SaveUpdates(updates), "update registration");
    WriteBytes(a_intfc, kLosRecord, pure::SaveLos(los), "LOS registration");
    Write(a_intfc, kTrackedStatsRecord, std::vector<std::uint64_t>{ trackedStats.begin(), trackedStats.end() }, "tracked stats registration");
}

bool LoadRecord(const F4SE::SerializationInterface* a_intfc, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length)
{
    const auto resolve = [&](std::uint32_t a_saved) { return a_intfc->ResolveFormID(a_saved).value_or(0); };
    const auto handle = [&](std::uint64_t a_saved) { return a_intfc->ResolveHandle(a_saved).value_or(0); };
    switch (a_type) {
    case kWordRecord: {
        const auto rows = Read<std::pair<std::uint32_t, std::uint32_t>>(a_intfc, a_version, a_length, "word");
        const std::scoped_lock guard(lock);
        for (const auto& [word, flags] : rows) {
            if (const auto id = resolve(word)) book.words[id] |= flags;
        }
        return true;
    }
    case kShoutRecord: {
        const auto rows = Read<std::array<std::uint32_t, 3>>(a_intfc, a_version, a_length, "shout");
        const std::scoped_lock guard(lock);
        for (const auto& row : rows) {
            const auto actor = resolve(row[0]);
            const auto shout = resolve(row[1]);
            if (actor && shout) book.LoadShoutRow(actor, shout, row[2]);
        }
        return true;
    }
    case kRecoveryRecord: {
        const auto rows = Read<std::pair<std::uint32_t, float>>(a_intfc, a_version, a_length, "shout cooldown");
        const auto now = VMTimeMs();
        const std::scoped_lock guard(lock);
        for (const auto& [actor, seconds] : rows) {
            if (const auto id = resolve(actor)) recovery[id] = { seconds, now };
        }
        return true;
    }
    case kControlsRecord: {
        const auto rows = Read<std::array<std::uint32_t, 3>>(a_intfc, a_version, a_length, "player controls");
        pure::ControlBits effective;
        {
            const std::scoped_lock guard(lock);
            if (!rows.empty()) controls.Load(rows.front());
            effective = controls.Effective();
        }
        ApplyControls(effective);
        return true;
    }
    case kUpdateRecord: {
        const auto bytes = ReadBytes(a_intfc, a_version, a_length, "update registration");
        const std::scoped_lock guard(lock);
        if (bytes && !pure::LoadUpdates(*bytes, handle, updates)) spdlog::error("Fusion:Skyrim: update registration record truncated");
        return true;
    }
    case kLosRecord: {
        const auto bytes = ReadBytes(a_intfc, a_version, a_length, "LOS registration");
        const std::scoped_lock guard(lock);
        if (bytes && !pure::LoadLos(*bytes, handle, resolve, los)) spdlog::error("Fusion:Skyrim: LOS registration record truncated");
        return true;
    }
    case kTrackedStatsRecord: {
        const auto rows = Read<std::uint64_t>(a_intfc, a_version, a_length, "tracked stats registration");
        const std::scoped_lock guard(lock);
        for (const auto saved : rows) {
            if (const auto h = handle(saved)) trackedStats.insert(h);
        }
        return true;
    }
    default:
        return false;
    }
}

void Revert()
{
    cart::Revert();
    bool hadLayer = false;
    {
        const std::scoped_lock guard(lock);
        book = {};
        recovery.clear();
        controls = {};
        updates = {};
        los.clear();
        trackedStats.clear();
        hadLayer = static_cast<bool>(controlLayer);
    }
    if (hadLayer) ApplyControls({});
}

void OnGameDataReady()
{
    using add_t = bool (*)(std::int32_t, const RE::BSFixedString&, const char*, std::int32_t, bool);
    static REL::Relocation<add_t> addStat{ ids::MiscStatAddStat };
    std::size_t added = 0;
    for (const auto& stat : pure::kSkyrimStats) {
        if (addStat(static_cast<std::int32_t>(stat.type), RE::BSFixedString(stat.name), stat.name, 0, false)) ++added;
    }
    spdlog::info("Fusion:Skyrim: {} of {} Skyrim stats added to Fallout 4's stat manager", added, std::size(pure::kSkyrimStats));

    using sink_t = void (*)(RE::BSTEventSink<RE::TESTrackedStatsEvent>*);
    static REL::Relocation<sink_t> registerSink{ ids::TrackedStatsRegisterSink };
    static TrackedStatsSink sink;
    registerSink(&sink);
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;

    vm.BindNativeMethod(kScript, "ActorValueByName", ActorValueByName);
    // Not a tasklet (not tasklet-callable): the progression API expects the main thread.
    vm.BindNativeMethod(kScript, "IncrementSkill", IncrementSkill, false, false);
    vm.BindNativeMethod(kScript, "GetValueMax", +[](Global, RE::Actor* a_actor, RE::ActorValueInfo* a_value) {
        // Skyrim's maximum: base plus permanent modifiers plus buffs and debuffs, without damage.
        return a_actor && a_value ? a_actor->GetPermanentActorValue(*a_value) + a_actor->GetModifier(RE::ACTOR_VALUE_MODIFIER::kTemporary, *a_value) : 0.0f;
    });
    vm.BindNativeMethod(kScript, "GetInventoryWeight", +[](Global, RE::TESObjectREFR* a_ref) {
        // What Actor::IsOverEncumbered compares against the carry weight.
        return a_ref ? a_ref->GetWeightInContainer() : 0.0f;
    });

    // Updates: a Fallout 4 timer on every script bound to the form, alias or effect (Skyrim's per-handle event).
    BindSelfNative(vm, kScript, "RegisterForUpdate", +[](Global, const Variable* a_self, float a_interval) {
        RegisterForUpdate(a_self, pure::kRepeatUpdate, a_interval);
    });
    BindSelfNative(vm, kScript, "RegisterForSingleUpdate", +[](Global, const Variable* a_self, float a_interval) {
        RegisterForUpdate(a_self, pure::kSingleUpdate, a_interval);
    });
    BindSelfNative(vm, kScript, "UnregisterForUpdate", +[](Global, const Variable* a_self) { UnregisterForUpdate(a_self, false); });
    BindSelfNative(vm, kScript, "RegisterForUpdateGameTime", +[](Global, const Variable* a_self, float a_interval) {
        RegisterForUpdate(a_self, pure::kRepeatGameUpdate, a_interval);
    });
    BindSelfNative(vm, kScript, "RegisterForSingleUpdateGameTime", +[](Global, const Variable* a_self, float a_interval) {
        RegisterForUpdate(a_self, pure::kSingleGameUpdate, a_interval);
    });
    BindSelfNative(vm, kScript, "UnregisterForUpdateGameTime", +[](Global, const Variable* a_self) { UnregisterForUpdate(a_self, true); });
    BindSelfNative(vm, kScript, "RearmUpdate", +[](Global, const Variable* a_self, std::int32_t a_timerID) {
        const auto object = ObjectOf(a_self);
        const auto id = static_cast<std::uint32_t>(a_timerID);
        float interval{};
        {
            const std::scoped_lock guard(lock);
            interval = updates.Rearm(HandleOf(object), id);
        }
        if (interval > 0.0f) StartTimer(object, id, interval);
    });

    // Line of sight
    BindSelfNative(vm, kScript, "RegisterForLOS", +[](Global, const Variable* a_self, RE::Actor* a_viewer, RE::TESObjectREFR* a_target) {
        if (const auto handle = HandleOf(ObjectOf(a_self)); handle && a_viewer && a_target) {
            const std::scoped_lock guard(lock);
            los.emplace(handle, Id(a_viewer), Id(a_target));
        }
        LosAll(a_self, a_viewer, a_target, { Los::kGain, Los::kLost });
    });
    BindSelfNative(vm, kScript, "RegisterForSingleLOSGain", +[](Global, const Variable* a_self, RE::Actor* a_viewer, RE::TESObjectREFR* a_target) {
        LosAll(a_self, a_viewer, a_target, { Los::kGain });
    });
    BindSelfNative(vm, kScript, "RegisterForSingleLOSLost", +[](Global, const Variable* a_self, RE::Actor* a_viewer, RE::TESObjectREFR* a_target) {
        LosAll(a_self, a_viewer, a_target, { Los::kLost });
    });
    BindSelfNative(vm, kScript, "UnregisterForLOSEvents", +[](Global, const Variable* a_self, RE::Actor* a_viewer, RE::TESObjectREFR* a_target) {
        {
            const std::scoped_lock guard(lock);
            los.erase({ HandleOf(ObjectOf(a_self)), Id(a_viewer), Id(a_target) });
        }
        LosAll(a_self, a_viewer, a_target, { Los::kUnregister });
    });
    BindSelfNative(vm, kScript, "RearmLOS", +[](Global, const Variable* a_self, RE::TESObjectREFR* a_viewer, RE::TESObjectREFR* a_target, bool a_gained) {
        const auto object = ObjectOf(a_self);
        bool repeating{};
        {
            const std::scoped_lock guard(lock);
            repeating = los.contains({ HandleOf(object), Id(a_viewer), Id(a_target) });
        }
        if (repeating) LosCall(a_gained ? Los::kLost : Los::kGain, object, FormHandle(a_viewer), FormHandle(a_target));
    });

    // Tracked stats (every stat, as Skyrim's argument-free RegisterForTrackedStatsEvent)
    BindSelfNative(vm, kScript, "RegisterForTrackedStats", +[](Global, const Variable* a_self) {
        if (const auto handle = HandleOf(ObjectOf(a_self))) {
            const std::scoped_lock guard(lock);
            trackedStats.insert(handle);
        }
    });
    BindSelfNative(vm, kScript, "UnregisterForTrackedStats", +[](Global, const Variable* a_self) {
        const auto handle = HandleOf(ObjectOf(a_self));
        const std::scoped_lock guard(lock);
        trackedStats.erase(handle);
    });

    // Player controls and achievements (main thread, like Fallout 4's input-layer natives)
    vm.BindNativeMethod(kScript, "DisablePlayerControls",
        +[](Global, bool a_movement, bool a_fighting, bool a_camSwitch, bool a_looking, bool a_sneaking, bool a_menu, bool a_activate, bool a_journalTabs,
             std::int32_t a_povType) {
            SetPlayerControls(true, a_movement, a_fighting, a_camSwitch, a_looking, a_sneaking, a_menu, a_activate, a_journalTabs, a_povType);
        },
        false, false);
    vm.BindNativeMethod(kScript, "EnablePlayerControls",
        +[](Global, bool a_movement, bool a_fighting, bool a_camSwitch, bool a_looking, bool a_sneaking, bool a_menu, bool a_activate, bool a_journalTabs,
             std::int32_t a_povType) {
            SetPlayerControls(false, a_movement, a_fighting, a_camSwitch, a_looking, a_sneaking, a_menu, a_activate, a_journalTabs, a_povType);
        },
        false, false);
    vm.BindNativeMethod(kScript, "AddAchievement", AddAchievement);

    // Words of power and shouts
    vm.BindNativeMethod(kScript, "TeachWord", +[](Global, RE::TESWordOfPower* a_word) {
        const std::scoped_lock guard(lock);
        if (a_word) book.Teach(Id(a_word));
    });
    vm.BindNativeMethod(kScript, "UnlockWord", +[](Global, RE::TESWordOfPower* a_word) {
        const std::scoped_lock guard(lock);
        if (a_word) book.Unlock(Id(a_word));
    });
    vm.BindNativeMethod(kScript, "IsWordUnlocked", +[](Global, RE::TESWordOfPower* a_word) {
        const std::scoped_lock guard(lock);
        return a_word && book.IsUnlocked(Id(a_word));
    });
    vm.BindNativeMethod(kScript, "AddShout", +[](Global, RE::Actor* a_actor, RE::TESShout* a_shout) {
        const std::scoped_lock guard(lock);
        return a_actor && a_shout && book.Add(Id(a_actor), Id(a_shout));
    });
    vm.BindNativeMethod(kScript, "RemoveShout", +[](Global, RE::Actor* a_actor, RE::TESShout* a_shout) {
        const std::scoped_lock guard(lock);
        return a_actor && a_shout && book.Remove(Id(a_actor), Id(a_shout));
    });
    vm.BindNativeMethod(kScript, "EquipShout", +[](Global, RE::Actor* a_actor, RE::TESShout* a_shout) {
        const std::scoped_lock guard(lock);
        if (a_actor && a_shout) book.Equip(Id(a_actor), Id(a_shout));
    });
    vm.BindNativeMethod(kScript, "UnequipShout", +[](Global, RE::Actor* a_actor, RE::TESShout* a_shout) {
        const std::scoped_lock guard(lock);
        if (a_actor && a_shout) book.Unequip(Id(a_actor), Id(a_shout));
    });
    vm.BindNativeMethod(kScript, "GetEquippedShout", +[](Global, RE::Actor* a_actor) -> RE::TESShout* {
        std::uint32_t shout{};
        {
            const std::scoped_lock guard(lock);
            shout = a_actor ? book.Equipped(Id(a_actor)) : 0;
        }
        return shout ? RE::TESForm::GetFormByID<RE::TESShout>(shout) : nullptr;
    });
    vm.BindNativeMethod(kScript, "SetVoiceRecoveryTime", +[](Global, RE::Actor* a_actor, float a_seconds) {
        if (!a_actor) return;
        if (providerSetRecovery) return providerSetRecovery(a_actor, a_seconds);
        const auto now = VMTimeMs();
        const std::scoped_lock guard(lock);
        recovery[Id(a_actor)] = { a_seconds, now };
    });
    vm.BindNativeMethod(kScript, "GetVoiceRecoveryTime", +[](Global, RE::Actor* a_actor) {
        if (!a_actor) return 0.0f;
        if (providerGetRecovery) return providerGetRecovery(a_actor);
        const auto now = VMTimeMs();
        const std::scoped_lock guard(lock);
        const auto it = recovery.find(Id(a_actor));
        if (it == recovery.end()) return 0.0f;
        return pure::RecoveryLeft(it->second.seconds, static_cast<float>(now - it->second.startVMms) / 1000.0f);
    });

    // Actor / Faction / Game
    vm.BindNativeMethod(kScript, "GetEquippedArmorInSlot", +[](Global, RE::Actor* a_actor, std::int32_t a_slot) -> RE::TESObjectARMO* {
        const auto index = pure::BipedIndex(a_slot);
        const auto* biped = a_actor && index >= 0 ? a_actor->biped.get() : nullptr;
        auto* item = biped ? biped->object[index].parent.object : nullptr;
        return item ? item->As<RE::TESObjectARMO>() : nullptr;
    });
    vm.BindNativeMethod(kScript, "GetReaction", +[](Global, RE::TESFaction* a_faction, RE::TESFaction* a_other) {
        if (!a_faction || !a_other) return 0;
        for (const auto* reaction : a_faction->reactionList) {
            if (reaction && reaction->form == a_other) return static_cast<std::int32_t>(reaction->fightReaction);
        }
        return 0;
    });
    // One direction only, as Skyrim: what Faction.SetAlly / SetEnemy do for each direction.
    vm.BindNativeMethod(kScript, "SetReaction", +[](Global, RE::TESFaction* a_faction, RE::TESFaction* a_other, std::int32_t a_value) {
        if (!a_faction || !a_other) return;
        using set_t = void (*)(RE::TESFaction*, RE::TESFaction*, std::int32_t);
        using clear_t = void (*)(RE::ProcessLists*);
        static REL::Relocation<set_t> setReaction{ ids::SetFactionFightReaction };
        static REL::Relocation<clear_t> clearCached{ ids::ClearCachedFactionFightReactions };
        setReaction(a_faction, a_other, std::clamp(a_value, 0, 3));
        if (auto* lists = RE::ProcessLists::GetSingleton()) clearCached(lists);
    });
    vm.BindNativeMethod(kScript, "GetSunPositionX", +[](Global) { return SunAxis(0); });
    vm.BindNativeMethod(kScript, "GetSunPositionY", +[](Global) { return SunAxis(1); });
    vm.BindNativeMethod(kScript, "GetSunPositionZ", +[](Global) { return SunAxis(2); });

    cart::Register(vm);

    spdlog::info("Fusion:Skyrim natives bound");
    return true;
}
}

bool FusionPapyrus_IsWordUnlocked(std::uint32_t a_wordFormID)
{
    const std::scoped_lock guard(fusionpapyrus::skyrim::lock);
    return fusionpapyrus::skyrim::book.IsUnlocked(a_wordFormID);
}

bool FusionPapyrus_IsWordKnown(std::uint32_t a_wordFormID)
{
    const std::scoped_lock guard(fusionpapyrus::skyrim::lock);
    return fusionpapyrus::skyrim::book.IsKnown(a_wordFormID);
}

void FusionPapyrus_UnlockWord(std::uint32_t a_wordFormID)
{
    const std::scoped_lock guard(fusionpapyrus::skyrim::lock);
    fusionpapyrus::skyrim::book.Unlock(a_wordFormID);
}

bool FusionPapyrus_IsShoutKnown(std::uint32_t a_actorFormID, std::uint32_t a_shoutFormID)
{
    const std::scoped_lock guard(fusionpapyrus::skyrim::lock);
    return fusionpapyrus::skyrim::book.Knows(a_actorFormID, a_shoutFormID);
}

void FusionPapyrus_SetShoutProvider(float (*a_getRecovery)(RE::Actor*), void (*a_setRecovery)(RE::Actor*, float))
{
    fusionpapyrus::skyrim::providerGetRecovery = a_getRecovery;
    fusionpapyrus::skyrim::providerSetRecovery = a_setRecovery;
    spdlog::info("Fusion:Skyrim: shout cooldowns now come from a provider");
}
