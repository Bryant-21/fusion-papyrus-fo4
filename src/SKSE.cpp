#include "pch.h"

#include "SKSE.h"
#include "SKSEPure.h"

#include <RE/N/NiUpdateData.h>

#include <map>
#include <mutex>
#include <variant>

namespace fusionpapyrus::skse {
namespace {
using Global = std::monostate;
using RE::BSScript::Variable;
using Object = RE::BSScript::Object;
using ObjectPtr = RE::BSTSmartPointer<Object>;
constexpr std::uint32_t kRecordVersion = 1;

struct FormArg
{
    RE::TESFormID id{};
};
using EventArg = std::variant<bool, std::int32_t, float, std::string, FormArg>;
struct PendingEvent
{
    std::string name;
    std::vector<EventArg> args;
};

std::mutex lock;
pure::ModEventBook modEvents;  // callbacks are "Script.Function": the script the registration came from
std::map<std::int32_t, PendingEvent> pending;
std::int32_t nextEvent = 1;

RE::BSScript::IVirtualMachine* VM()
{
    const auto* game = RE::GameVM::GetSingleton();
    return game ? game->GetVM().get() : nullptr;
}

ObjectPtr ObjectOf(const Variable* a_var)
{
    if (!a_var || !a_var->is<Object>()) return {};
    return RE::BSScript::get<Object>(*a_var);
}

std::uint64_t HandleOf(const ObjectPtr& a_object)
{
    auto* vm = VM();
    if (!vm || !a_object) return 0;
    const auto handle = a_object->GetHandle();
    return handle == vm->GetObjectHandlePolicy().EmptyHandle() ? 0 : handle;
}

// The form or alias a script object is bound to.
std::pair<RE::TESForm*, RE::BGSBaseAlias*> BoundTo(const Variable* a_self)
{
    auto* vm = VM();
    const auto handle = HandleOf(ObjectOf(a_self));
    std::uint32_t type{};
    if (!vm || !handle || !vm->GetObjectHandlePolicy().GetHandleType(handle, type)) return {};
    auto* object = vm->GetObjectHandlePolicy().GetObjectForHandle(type, handle);
    if (type < static_cast<std::uint32_t>(RE::ENUM_FORM_ID::kTotal)) return { static_cast<RE::TESForm*>(object), nullptr };
    switch (type) {
    case RE::BSScript::kAlias:
    case RE::BSScript::kReferenceAlias:
    case RE::BSScript::kLocationAlias:
    case RE::BSScript::kRefCollectionAlias:
        return { nullptr, static_cast<RE::BGSBaseAlias*>(object) };
    default:
        return {};
    }
}

// ---- mod events ----------------------------------------------------------------------------------------------------

void Pack(RE::BSScript::IVirtualMachine& a_vm, const EventArg& a_arg, Variable& a_out)
{
    std::visit([&](const auto& a_value) {
        using T = std::decay_t<decltype(a_value)>;
        if constexpr (std::is_same_v<T, std::string>) a_out = RE::BSFixedString(a_value);
        else if constexpr (std::is_same_v<T, FormArg>) {
            if (auto* form = a_value.id ? RE::TESForm::GetFormByID(a_value.id) : nullptr)
                fusionframework::papyrus::PackForm(a_vm, RE::BSScript::GetVMTypeID<RE::TESForm>(), form, a_out);
        } else a_out = a_value;
    }, a_arg);
}

// Calls each registered script's callback with a_args; Skyrim delivers mod events to every listener.
void Dispatch(std::string_view a_event, std::vector<EventArg> a_args)
{
    auto* vm = VM();
    if (!vm) return;
    std::vector<std::pair<std::uint64_t, std::string>> callbacks;
    {
        const std::scoped_lock guard(lock);
        callbacks = modEvents.Callbacks(a_event);
    }
    const RE::BSTThreadScrapFunction<bool(RE::BSScrapArray<Variable>&)> arguments{ [vm, a_args](RE::BSScrapArray<Variable>& out) {
        RE::BSScrapArray<Variable> values{ static_cast<std::uint32_t>(a_args.size()) };
        for (std::uint32_t i = 0; i < values.size(); ++i) Pack(*vm, a_args[i], values[i]);
        out = std::move(values);
        return true;
    } };
    for (const auto& [handle, target] : callbacks) {
        const auto dot = target.rfind('.');
        if (dot == std::string::npos) continue;
        vm->DispatchMethodCall(handle, RE::BSFixedString(target.substr(0, dot)), RE::BSFixedString(target.substr(dot + 1)), arguments,
            RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>{});
    }
}

void RegisterForModEvent(Global, const Variable* a_self, RE::BSFixedString a_event, RE::BSFixedString a_callback)
{
    const auto object = ObjectOf(a_self);
    const auto handle = HandleOf(object);
    const auto* type = object ? object->GetTypeInfo() : nullptr;
    if (!handle || !type || a_event.empty() || a_callback.empty()) return;
    const std::scoped_lock guard(lock);
    // shortcut: one callback per handle and event, so two scripts on one form registering the same event keep the last; key by script too if a mod needs both.
    modEvents.Register(handle, a_event.c_str(), std::string(type->GetName()) + "." + a_callback.c_str());
}

std::int32_t CreateEvent(Global, RE::BSFixedString a_event)
{
    if (a_event.empty()) return 0;
    const std::scoped_lock guard(lock);
    const auto handle = nextEvent++;
    if (nextEvent <= 0) nextEvent = 1;
    pending[handle] = { a_event.c_str(), {} };
    return handle;
}

void Push(std::int32_t a_handle, EventArg a_arg)
{
    const std::scoped_lock guard(lock);
    if (const auto it = pending.find(a_handle); it != pending.end()) it->second.args.push_back(std::move(a_arg));
}

bool SendEvent(Global, std::int32_t a_handle)
{
    PendingEvent event;
    {
        const std::scoped_lock guard(lock);
        const auto it = pending.find(a_handle);
        if (it == pending.end()) return false;
        event = std::move(it->second);
        pending.erase(it);
    }
    Dispatch(event.name, std::move(event.args));
    return true;
}

// ---- forms, quests, plugins ----------------------------------------------------------------------------------------

std::int32_t GetType(Global, RE::TESForm* a_form)
{
    if (!a_form) return 0;
    if (const auto* part = a_form->As<RE::BGSHeadPart>()) return static_cast<std::int32_t>(std::to_underlying(part->type.get()));
    return pure::SkyrimFormType(a_form->GetFormTypeString());
}

RE::BSFixedString GetName(Global, const Variable* a_self)
{
    const auto [form, alias] = BoundTo(a_self);
    if (alias) return alias->aliasName;
    return form ? RE::BSFixedString(RE::TESFullName::GetFullName(*form)) : RE::BSFixedString();
}

RE::TESFile* RegularFile(std::int32_t a_index)
{
    auto* data = RE::TESDataHandler::GetSingleton();
    if (!data || a_index < 0 || a_index > 0xFE) return nullptr;
    for (auto* file : data->compiledFileCollection.files) {
        if (file && file->compileIndex == a_index) return file;
    }
    return nullptr;
}

RE::TESFile* LightFile(std::int32_t a_index)
{
    auto* data = RE::TESDataHandler::GetSingleton();
    if (!data || a_index < 0) return nullptr;
    for (auto* file : data->compiledFileCollection.smallFiles) {
        if (file && file->smallFileCompileIndex == a_index) return file;
    }
    return nullptr;
}

template <bool Light>
std::int32_t FileByName(RE::BSFixedString a_name)
{
    constexpr std::int32_t missing = Light ? 0xFFFF : 0xFF;
    auto* data = RE::TESDataHandler::GetSingleton();
    if (!data) return missing;
    for (auto* file : Light ? data->compiledFileCollection.smallFiles : data->compiledFileCollection.files) {
        if (file && _stricmp(file->filename, a_name.c_str()) == 0) return Light ? file->smallFileCompileIndex : file->compileIndex;
    }
    return missing;
}

RE::BSFixedString FileText(const RE::TESFile* a_file, const RE::BSString RE::TESFile::*a_field)
{
    return a_file ? RE::BSFixedString((a_file->*a_field).c_str()) : RE::BSFixedString();
}

void SetPerkPoints(std::int32_t a_points)
{
    if (auto* player = RE::PlayerCharacter::GetSingleton()) player->perkCount = static_cast<std::int8_t>(static_cast<std::uint8_t>(std::clamp(a_points, 0, 255)));
}

std::int32_t GetPerkPoints()
{
    const auto* player = RE::PlayerCharacter::GetSingleton();
    return player ? static_cast<std::uint8_t>(player->perkCount) : 0;
}

// ---- leveled lists and magic items ---------------------------------------------------------------------------------

RE::LEVELED_OBJECT* LeveledEntry(RE::TESForm* a_form, std::int32_t a_n)
{
    auto* list = a_form ? a_form->As<RE::TESLeveledList>() : nullptr;
    return list && list->leveledLists && a_n >= 0 && a_n < list->baseListCount ? &list->leveledLists[a_n] : nullptr;
}

RE::EffectItem* Effect(RE::TESForm* a_form, std::int32_t a_index)
{
    auto* item = a_form ? a_form->As<RE::MagicItem>() : nullptr;
    return item && a_index >= 0 && static_cast<std::uint32_t>(a_index) < item->listOfEffects.size() ? item->listOfEffects[a_index] : nullptr;
}

template <class T, class Read>
std::vector<T> EachEffect(RE::TESForm* a_form, Read a_read)
{
    std::vector<T> out;
    if (auto* item = a_form ? a_form->As<RE::MagicItem>() : nullptr) {
        for (auto* effect : item->listOfEffects) out.push_back(effect ? a_read(*effect) : T{});
    }
    return out;
}

// Skyrim's spell cost per effect (UESP): base cost scaled by magnitude and duration (in tens of seconds), to the 1.1.
float EffectCost(const RE::EffectItem& a_effect)
{
    const float base = a_effect.effectSetting ? a_effect.effectSetting->data.baseCost : 0.0f;
    const float magnitude = std::max(a_effect.data.magnitude, 1.0f);
    const float duration = std::max(static_cast<float>(a_effect.data.duration) / 10.0f, 1.0f);
    return base * std::pow(magnitude * duration, 1.1f);
}

// ---- cells ---------------------------------------------------------------------------------------------------------

std::vector<RE::TESObjectREFR*> CellRefs(RE::TESObjectCELL* a_cell, std::int32_t a_type)
{
    std::vector<RE::TESObjectREFR*> out;
    if (!a_cell) return out;
    a_cell->ForEachReference([&](RE::TESObjectREFR* a_ref) {
        const auto* base = a_ref ? a_ref->GetObjectReference() : nullptr;
        if (base && (a_type == 0 || pure::SkyrimFormType(base->GetFormTypeString()) == a_type)) out.push_back(a_ref);
        return RE::BSContainer::ForEachResult::kContinue;
    });
    return out;
}

// ---- NetImmerse ----------------------------------------------------------------------------------------------------

RE::NiAVObject* Node(RE::TESObjectREFR* a_ref, const RE::BSFixedString& a_node, bool a_firstPerson)
{
    auto* root = a_ref ? a_ref->Get3D(a_firstPerson) : nullptr;
    return root && !a_node.empty() ? root->GetObjectByName(a_node) : nullptr;
}

// FO4 keeps a node's axes in the rows of its rotation, Skyrim in the columns.
pure::Matrix ToMatrix(const RE::NiMatrix3& a_m)
{
    pure::Matrix out{};
    for (std::size_t r = 0; r < 3; ++r)
        for (std::size_t c = 0; c < 3; ++c) out[r * 3 + c] = a_m.entry[c][r];
    return out;
}

void FromMatrix(const pure::Matrix& a_m, RE::NiMatrix3& a_out)
{
    for (std::size_t r = 0; r < 3; ++r)
        for (std::size_t c = 0; c < 3; ++c) a_out.entry[c][r] = a_m[r * 3 + c];
}

std::vector<float> NodeVector(Global, RE::TESObjectREFR* a_ref, RE::BSFixedString a_node, bool a_firstPerson, std::int32_t a_kind)
{
    const auto* node = Node(a_ref, a_node, a_firstPerson);
    if (!node || a_kind < 0 || a_kind > 5) return {};
    const auto& transform = a_kind % 2 == 0 ? node->world : node->local;
    switch (a_kind / 2) {
    case 0: return { transform.translate.x, transform.translate.y, transform.translate.z };
    case 1: {
        const auto angles = pure::MatrixToEuler(ToMatrix(transform.rotate));
        return { angles.begin(), angles.end() };
    }
    default: {
        const auto m = ToMatrix(transform.rotate);
        return { m.begin(), m.end() };
    }
    }
}

bool SetNodeVector(Global, RE::TESObjectREFR* a_ref, RE::BSFixedString a_node, bool a_firstPerson, std::int32_t a_kind, std::vector<float> a_values)
{
    auto* node = Node(a_ref, a_node, a_firstPerson);
    const std::size_t needed = a_kind == 5 ? 9 : 3;
    if (!node || (a_kind != 1 && a_kind != 3 && a_kind != 5) || a_values.size() < needed) return false;
    auto& local = node->local;
    if (a_kind == 1) local.translate = { a_values[0], a_values[1], a_values[2] };
    else if (a_kind == 3) FromMatrix(pure::EulerToMatrix(a_values[0], a_values[1], a_values[2]), local.rotate);
    else {
        pure::Matrix m{};
        std::copy_n(a_values.begin(), 9, m.begin());
        FromMatrix(m, local.rotate);
    }
    RE::NiUpdateData data{};
    node->UpdateDownwardPass(data, 0);
    return true;
}
}

void Save(const F4SE::SerializationInterface* a_intfc)
{
    std::string bytes;
    {
        const std::scoped_lock guard(lock);
        bytes = pure::SaveModEvents(modEvents);
    }
    if (!bytes.empty() && !a_intfc->WriteRecord(kModEventRecord, kRecordVersion, bytes.data(), static_cast<std::uint32_t>(bytes.size()))) {
        spdlog::error("Fusion:SKSE: mod event registration co-save write failed");
    }
}

bool LoadRecord(const F4SE::SerializationInterface* a_intfc, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length)
{
    if (a_type != kModEventRecord) return false;
    std::string bytes(a_length, '\0');
    if (a_version != kRecordVersion || a_intfc->ReadRecordData(bytes.data(), a_length) != a_length) {
        spdlog::error("Fusion:SKSE: mod event record v{} ({} bytes) unreadable", a_version, a_length);
        return true;
    }
    const auto handle = [&](std::uint64_t a_saved) { return a_intfc->ResolveHandle(a_saved).value_or(0); };
    const std::scoped_lock guard(lock);
    if (!pure::LoadModEvents(bytes, handle, modEvents)) spdlog::error("Fusion:SKSE: mod event record truncated");
    return true;
}

void Revert()
{
    const std::scoped_lock guard(lock);
    modEvents = {};
    pending.clear();
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;

    // mod events
    BindSelfNative(vm, kScript, "RegisterForModEvent", RegisterForModEvent);
    BindSelfNative(vm, kScript, "UnregisterForModEvent", +[](Global, const Variable* a_self, RE::BSFixedString a_event) {
        const std::scoped_lock guard(lock);
        modEvents.Unregister(HandleOf(ObjectOf(a_self)), a_event.c_str());
    });
    BindSelfNative(vm, kScript, "UnregisterForAllModEvents", +[](Global, const Variable* a_self) {
        const std::scoped_lock guard(lock);
        modEvents.UnregisterAll(HandleOf(ObjectOf(a_self)));
    });
    BindSelfNative(vm, kScript, "SendModEvent", +[](Global, const Variable* a_self, RE::BSFixedString a_event, RE::BSFixedString a_str, float a_num) {
        if (a_event.empty()) return;
        const auto [form, alias] = BoundTo(a_self);
        auto* sender = form ? form : alias ? alias->owningQuest : nullptr;
        Dispatch(a_event.c_str(), { std::string(a_event.c_str()), std::string(a_str.c_str()), a_num, FormArg{ sender ? sender->GetFormID() : 0 } });
    });
    vm.BindNativeMethod(kScript, "Create", CreateEvent);
    vm.BindNativeMethod(kScript, "PushBool", +[](Global, std::int32_t a_handle, bool a_value) { Push(a_handle, a_value); });
    vm.BindNativeMethod(kScript, "PushInt", +[](Global, std::int32_t a_handle, std::int32_t a_value) { Push(a_handle, a_value); });
    vm.BindNativeMethod(kScript, "PushFloat", +[](Global, std::int32_t a_handle, float a_value) { Push(a_handle, a_value); });
    vm.BindNativeMethod(kScript, "PushString", +[](Global, std::int32_t a_handle, RE::BSFixedString a_value) { Push(a_handle, std::string(a_value.c_str())); });
    vm.BindNativeMethod(kScript, "PushForm", +[](Global, std::int32_t a_handle, RE::TESForm* a_value) { Push(a_handle, FormArg{ a_value ? a_value->GetFormID() : 0 }); });
    vm.BindNativeMethod(kScript, "Send", SendEvent);
    vm.BindNativeMethod(kScript, "Release", +[](Global, std::int32_t a_handle) {
        const std::scoped_lock guard(lock);
        pending.erase(a_handle);
    });

    // strings, form types, editor ID lookups
    vm.BindNativeMethod(kScript, "Split", +[](Global, RE::BSFixedString a_string, RE::BSFixedString a_delims) {
        std::vector<RE::BSFixedString> out;
        for (const auto& token : pure::SplitAny(a_string.c_str(), a_delims.c_str())) out.emplace_back(token);
        return out;
    });
    vm.BindNativeMethod(kScript, "GetType", GetType);
    vm.BindNativeMethod(kScript, "GetHeadPart", +[](Global, RE::BSFixedString a_id) { return RE::TESForm::GetFormByEditorID<RE::BGSHeadPart>(a_id); });
    vm.BindNativeMethod(kScript, "GetKeyword", +[](Global, RE::BSFixedString a_id) { return RE::TESForm::GetFormByEditorID<RE::BGSKeyword>(a_id); });
    vm.BindNativeMethod(kScript, "GetQuest", +[](Global, RE::BSFixedString a_id) { return RE::TESForm::GetFormByEditorID<RE::TESQuest>(a_id); });
    vm.BindNativeMethod(kScript, "GetRace", +[](Global, RE::BSFixedString a_id) { return RE::TESForm::GetFormByEditorID<RE::TESRace>(a_id); });

    // aliases and quests
    vm.BindNativeMethod(kScript, "GetID", +[](Global, RE::BGSBaseAlias* a_alias) { return a_alias ? static_cast<std::int32_t>(a_alias->aliasID) : -1; });
    BindSelfNative(vm, kScript, "GetName", GetName);
    vm.BindNativeMethod(kScript, "GetAliasByName", +[](Global, RE::TESQuest* a_quest, RE::BSFixedString a_name) -> RE::BGSBaseAlias* {
        if (!a_quest || a_name.empty()) return nullptr;
        for (auto* alias : a_quest->aliases) {
            if (alias && _stricmp(alias->aliasName.c_str(), a_name.c_str()) == 0) return alias;
        }
        return nullptr;
    });
    vm.BindNativeMethod(kScript, "GetAliases", +[](Global, RE::TESQuest* a_quest) {
        std::vector<RE::BGSBaseAlias*> out;
        if (a_quest) out.assign(a_quest->aliases.begin(), a_quest->aliases.end());
        return out;
    });
    vm.BindNativeMethod(kScript, "GetNthAlias", +[](Global, RE::TESQuest* a_quest, std::int32_t a_index) -> RE::BGSBaseAlias* {
        return a_quest && a_index >= 0 && static_cast<std::uint32_t>(a_index) < a_quest->aliases.size() ? a_quest->aliases[a_index] : nullptr;
    });
    vm.BindNativeMethod(kScript, "GetNumAliases", +[](Global, RE::TESQuest* a_quest) { return a_quest ? static_cast<std::int32_t>(a_quest->aliases.size()) : 0; });
    vm.BindNativeMethod(kScript, "GetPriority", +[](Global, RE::TESQuest* a_quest) { return a_quest ? static_cast<std::int32_t>(static_cast<std::uint8_t>(a_quest->data.priority)) : 0; });

    // plugins
    vm.BindNativeMethod(kScript, "GetModCount", +[](Global) {
        const auto* data = RE::TESDataHandler::GetSingleton();
        return data ? static_cast<std::int32_t>(data->compiledFileCollection.files.size()) : 0;
    });
    vm.BindNativeMethod(kScript, "GetLightModCount", +[](Global) {
        const auto* data = RE::TESDataHandler::GetSingleton();
        return data ? static_cast<std::int32_t>(data->compiledFileCollection.smallFiles.size()) : 0;
    });
    vm.BindNativeMethod(kScript, "GetModName", +[](Global, std::int32_t a_index) {
        const auto* file = RegularFile(a_index);
        return file ? RE::BSFixedString(file->filename) : RE::BSFixedString();
    });
    vm.BindNativeMethod(kScript, "GetLightModName", +[](Global, std::int32_t a_index) {
        const auto* file = LightFile(a_index);
        return file ? RE::BSFixedString(file->filename) : RE::BSFixedString();
    });
    vm.BindNativeMethod(kScript, "GetModAuthor", +[](Global, std::int32_t a_index) { return FileText(RegularFile(a_index), &RE::TESFile::createdBy); });
    vm.BindNativeMethod(kScript, "GetLightModAuthor", +[](Global, std::int32_t a_index) { return FileText(LightFile(a_index), &RE::TESFile::createdBy); });
    vm.BindNativeMethod(kScript, "GetModDescription", +[](Global, std::int32_t a_index) { return FileText(RegularFile(a_index), &RE::TESFile::summary); });
    vm.BindNativeMethod(kScript, "GetLightModDescription", +[](Global, std::int32_t a_index) { return FileText(LightFile(a_index), &RE::TESFile::summary); });
    vm.BindNativeMethod(kScript, "GetModByName", +[](Global, RE::BSFixedString a_name) { return FileByName<false>(a_name); });
    vm.BindNativeMethod(kScript, "GetLightModByName", +[](Global, RE::BSFixedString a_name) { return FileByName<true>(a_name); });
    vm.BindNativeMethod(kScript, "GetModDependencyCount", +[](Global, std::int32_t a_index) {
        const auto* file = RegularFile(a_index);
        return file ? static_cast<std::int32_t>(file->masterCount) : 0;
    });
    vm.BindNativeMethod(kScript, "GetLightModDependencyCount", +[](Global, std::int32_t a_index) {
        const auto* file = LightFile(a_index);
        return file ? static_cast<std::int32_t>(file->masterCount) : 0;
    });
    vm.BindNativeMethod(kScript, "GetNthLightModDependency", +[](Global, std::int32_t a_index, std::int32_t a_n) {
        const auto* file = LightFile(a_index);
        if (!file || a_n < 0 || static_cast<std::uint32_t>(a_n) >= file->masterCount || !file->masterPtrs[a_n]) return 0xFF;
        return static_cast<std::int32_t>(file->masterPtrs[a_n]->compileIndex);
    });

    // perk points
    vm.BindNativeMethod(kScript, "GetPerkPoints", +[](Global) { return GetPerkPoints(); });
    vm.BindNativeMethod(kScript, "SetPerkPoints", +[](Global, std::int32_t a_points) { SetPerkPoints(a_points); });
    vm.BindNativeMethod(kScript, "ModPerkPoints", +[](Global, std::int32_t a_points) { SetPerkPoints(GetPerkPoints() + a_points); });

    // leveled lists
    vm.BindNativeMethod(kScript, "GetNumForms", +[](Global, RE::TESForm* a_form) {
        const auto* list = a_form ? a_form->As<RE::TESLeveledList>() : nullptr;
        return list ? static_cast<std::int32_t>(list->baseListCount) : 0;
    });
    vm.BindNativeMethod(kScript, "LeveledEntryForm", +[](Global, RE::TESForm* a_form, std::int32_t a_n) {
        const auto* entry = LeveledEntry(a_form, a_n);
        return entry ? entry->form : nullptr;
    });
    vm.BindNativeMethod(kScript, "GetNthLevel", +[](Global, RE::TESForm* a_form, std::int32_t a_n) {
        const auto* entry = LeveledEntry(a_form, a_n);
        return entry ? static_cast<std::int32_t>(entry->level) : 0;
    });
    vm.BindNativeMethod(kScript, "GetNthCount", +[](Global, RE::TESForm* a_form, std::int32_t a_n) {
        const auto* entry = LeveledEntry(a_form, a_n);
        return entry ? static_cast<std::int32_t>(entry->count) : 0;
    });
    vm.BindNativeMethod(kScript, "SetNthLevel", +[](Global, RE::TESForm* a_form, std::int32_t a_n, std::int32_t a_level) {
        if (auto* entry = LeveledEntry(a_form, a_n)) entry->level = static_cast<std::uint16_t>(std::clamp(a_level, 0, 0xFFFF));
    });
    vm.BindNativeMethod(kScript, "SetNthCount", +[](Global, RE::TESForm* a_form, std::int32_t a_n, std::int32_t a_count) {
        if (auto* entry = LeveledEntry(a_form, a_n)) entry->count = static_cast<std::uint16_t>(std::clamp(a_count, 0, 0xFFFF));
    });
    vm.BindNativeMethod(kScript, "GetChanceNone", +[](Global, RE::TESForm* a_form) {
        const auto* list = a_form ? a_form->As<RE::TESLeveledList>() : nullptr;
        return list ? static_cast<std::int32_t>(list->chanceNone) : 0;
    });
    vm.BindNativeMethod(kScript, "SetChanceNone", +[](Global, RE::TESForm* a_form, std::int32_t a_chance) {
        if (auto* list = a_form ? a_form->As<RE::TESLeveledList>() : nullptr) list->chanceNone = static_cast<std::int8_t>(std::clamp(a_chance, 0, 100));
    });
    vm.BindNativeMethod(kScript, "GetChanceGlobal", +[](Global, RE::TESLevItem* a_list) { return a_list ? a_list->chanceGlobal : nullptr; });
    vm.BindNativeMethod(kScript, "SetChanceGlobal", +[](Global, RE::TESLevItem* a_list, RE::TESGlobal* a_global) {
        if (a_list) a_list->chanceGlobal = a_global;
    });

    // magic items
    vm.BindNativeMethod(kScript, "GetNumEffects", +[](Global, RE::TESForm* a_form) {
        const auto* item = a_form ? a_form->As<RE::MagicItem>() : nullptr;
        return item ? static_cast<std::int32_t>(item->listOfEffects.size()) : 0;
    });
    vm.BindNativeMethod(kScript, "GetNthEffectMagnitude", +[](Global, RE::TESForm* a_form, std::int32_t a_i) {
        const auto* effect = Effect(a_form, a_i);
        return effect ? effect->data.magnitude : 0.0f;
    });
    vm.BindNativeMethod(kScript, "GetNthEffectArea", +[](Global, RE::TESForm* a_form, std::int32_t a_i) {
        const auto* effect = Effect(a_form, a_i);
        return effect ? effect->data.area : 0;
    });
    vm.BindNativeMethod(kScript, "GetNthEffectDuration", +[](Global, RE::TESForm* a_form, std::int32_t a_i) {
        const auto* effect = Effect(a_form, a_i);
        return effect ? effect->data.duration : 0;
    });
    vm.BindNativeMethod(kScript, "GetNthEffectMagicEffect", +[](Global, RE::TESForm* a_form, std::int32_t a_i) {
        const auto* effect = Effect(a_form, a_i);
        return effect ? effect->effectSetting : nullptr;
    });
    vm.BindNativeMethod(kScript, "SetNthEffectMagnitude", +[](Global, RE::TESForm* a_form, std::int32_t a_i, float a_value) {
        if (auto* effect = Effect(a_form, a_i)) effect->data.magnitude = a_value;
    });
    vm.BindNativeMethod(kScript, "SetNthEffectArea", +[](Global, RE::TESForm* a_form, std::int32_t a_i, std::int32_t a_value) {
        if (auto* effect = Effect(a_form, a_i)) effect->data.area = a_value;
    });
    vm.BindNativeMethod(kScript, "SetNthEffectDuration", +[](Global, RE::TESForm* a_form, std::int32_t a_i, std::int32_t a_value) {
        if (auto* effect = Effect(a_form, a_i)) effect->data.duration = a_value;
    });
    vm.BindNativeMethod(kScript, "GetCostliestEffectIndex", +[](Global, RE::TESForm* a_form) {
        const auto costs = EachEffect<float>(a_form, EffectCost);
        return costs.empty() ? -1 : static_cast<std::int32_t>(std::ranges::max_element(costs) - costs.begin());
    });
    vm.BindNativeMethod(kScript, "GetEffectMagnitudes", +[](Global, RE::TESForm* a_form) { return EachEffect<float>(a_form, [](const RE::EffectItem& e) { return e.data.magnitude; }); });
    vm.BindNativeMethod(kScript, "GetEffectAreas", +[](Global, RE::TESForm* a_form) { return EachEffect<std::int32_t>(a_form, [](const RE::EffectItem& e) { return e.data.area; }); });
    vm.BindNativeMethod(kScript, "GetEffectDurations", +[](Global, RE::TESForm* a_form) { return EachEffect<std::int32_t>(a_form, [](const RE::EffectItem& e) { return e.data.duration; }); });
    vm.BindNativeMethod(kScript, "GetMagicEffects", +[](Global, RE::TESForm* a_form) {
        return EachEffect<RE::EffectSetting*>(a_form, [](const RE::EffectItem& e) { return e.effectSetting; });
    });

    // cells
    vm.BindNativeMethod(kScript, "GetNumRefs", +[](Global, RE::TESObjectCELL* a_cell, std::int32_t a_type) { return static_cast<std::int32_t>(CellRefs(a_cell, a_type).size()); });
    vm.BindNativeMethod(kScript, "GetNthRef", +[](Global, RE::TESObjectCELL* a_cell, std::int32_t a_n, std::int32_t a_type) -> RE::TESObjectREFR* {
        const auto refs = CellRefs(a_cell, a_type);
        return a_n >= 0 && static_cast<std::size_t>(a_n) < refs.size() ? refs[a_n] : nullptr;
    });

    // ColorComponent (0xAARRGGBB)
    vm.BindNativeMethod(kScript, "GetAlpha", +[](Global, std::int32_t a_argb) { return pure::Channel(a_argb, 24); });
    vm.BindNativeMethod(kScript, "GetRed", +[](Global, std::int32_t a_argb) { return pure::Channel(a_argb, 16); });
    vm.BindNativeMethod(kScript, "GetGreen", +[](Global, std::int32_t a_argb) { return pure::Channel(a_argb, 8); });
    vm.BindNativeMethod(kScript, "GetBlue", +[](Global, std::int32_t a_argb) { return pure::Channel(a_argb, 0); });
    vm.BindNativeMethod(kScript, "SetAlpha", +[](Global, std::int32_t a_argb, std::int32_t a_v) { return pure::WithChannel(a_argb, 24, a_v); });
    vm.BindNativeMethod(kScript, "SetRed", +[](Global, std::int32_t a_argb, std::int32_t a_v) { return pure::WithChannel(a_argb, 16, a_v); });
    vm.BindNativeMethod(kScript, "SetGreen", +[](Global, std::int32_t a_argb, std::int32_t a_v) { return pure::WithChannel(a_argb, 8, a_v); });
    vm.BindNativeMethod(kScript, "SetBlue", +[](Global, std::int32_t a_argb, std::int32_t a_v) { return pure::WithChannel(a_argb, 0, a_v); });
    vm.BindNativeMethod(kScript, "GetHue", +[](Global, std::int32_t a_argb) { return pure::ToHsv(a_argb).h; });
    vm.BindNativeMethod(kScript, "GetSaturation", +[](Global, std::int32_t a_argb) { return pure::ToHsv(a_argb).s; });
    vm.BindNativeMethod(kScript, "GetValue", +[](Global, std::int32_t a_argb) { return pure::ToHsv(a_argb).v; });
    vm.BindNativeMethod(kScript, "SetHue", +[](Global, std::int32_t a_argb, float a_v) {
        auto hsv = pure::ToHsv(a_argb);
        hsv.h = a_v;
        return pure::FromHsv(a_argb, hsv);
    });
    vm.BindNativeMethod(kScript, "SetSaturation", +[](Global, std::int32_t a_argb, float a_v) {
        auto hsv = pure::ToHsv(a_argb);
        hsv.s = a_v;
        return pure::FromHsv(a_argb, hsv);
    });
    vm.BindNativeMethod(kScript, "SetValue", +[](Global, std::int32_t a_argb, float a_v) {
        auto hsv = pure::ToHsv(a_argb);
        hsv.v = a_v;
        return pure::FromHsv(a_argb, hsv);
    });

    // NetImmerse
    vm.BindNativeMethod(kScript, "HasNode", +[](Global, RE::TESObjectREFR* a_ref, RE::BSFixedString a_node, bool a_firstPerson) { return Node(a_ref, a_node, a_firstPerson) != nullptr; });
    vm.BindNativeMethod(kScript, "GetNodeScale", +[](Global, RE::TESObjectREFR* a_ref, RE::BSFixedString a_node, bool a_firstPerson) {
        const auto* node = Node(a_ref, a_node, a_firstPerson);
        return node ? node->local.scale : 0.0f;
    });
    vm.BindNativeMethod(kScript, "SetNodeScale", +[](Global, RE::TESObjectREFR* a_ref, RE::BSFixedString a_node, float a_scale, bool a_firstPerson) {
        if (auto* node = Node(a_ref, a_node, a_firstPerson)) {
            node->local.scale = a_scale;
            RE::NiUpdateData data{};
            node->UpdateDownwardPass(data, 0);
        }
    });
    vm.BindNativeMethod(kScript, "NodeVector", NodeVector);
    vm.BindNativeMethod(kScript, "SetNodeVector", SetNodeVector);
    vm.BindNativeMethod(kScript, "RelativeNodePosition", +[](Global, RE::TESObjectREFR* a_ref, RE::BSFixedString a_a, RE::BSFixedString a_b, bool a_firstPerson) {
        const auto* a = Node(a_ref, a_a, a_firstPerson);
        const auto* b = Node(a_ref, a_b, a_firstPerson);
        if (!a || !b) return std::vector<float>{};
        const auto d = b->world.translate - a->world.translate;
        return std::vector<float>{ d.x, d.y, d.z };
    });
    return true;
}
}
