#include "pch.h"

#include "JIP.h"
#include "LaneD.h"
#include "LaneDPure.h"
#include "NVSE.h"
#include "Store.h"

// JIP LN commands that need Fallout 4 systems: hotkeys (FO4 favorites), creature body parts (the converted
// creature's skin armor addons), the vanity wheel, teammate essentiality and script disabling. Behaviour follows
// JIP LN's commands; the code is ours. Also the C exports other mods read FNV form data through (LaneD.h).
namespace fusionpapyrus::jip {
namespace {
using Global = std::monostate;
using S = std::string;
using nvse::pure::ArrayID;
using nvse::pure::ArrayRef;
using nvse::pure::Element;
namespace ld = laned::pure;

constexpr std::int32_t kQuickkeys = 12;

// ---- Hotkeys: FNV's eight hotkeys are Fallout 4's twelve favorites (ExtraFavorite on the stack) ----------------

struct Hotkey
{
    std::uint32_t form{};
    float health{ -1.0f };
};
std::mutex hotkeyLock;
std::array<Hotkey, kQuickkeys> savedHotkeys;

std::array<Hotkey, kQuickkeys> CurrentHotkeys()
{
    std::array<Hotkey, kQuickkeys> out;
    auto* player = RE::PlayerCharacter::GetSingleton();
    auto* list = player ? player->inventoryList : nullptr;
    if (!list) return out;
    RE::BSAutoReadLock lock(list->rwLock);
    for (const auto& item : list->data)
        for (auto* stack = item.stackData.get(); stack && item.object; stack = stack->nextStack.get()) {
            auto* favorite = stack->extra ? stack->extra->GetByType<RE::ExtraFavorite>() : nullptr;
            if (!favorite || favorite->quickkeyIndex < 0 || favorite->quickkeyIndex >= kQuickkeys) continue;
            out[favorite->quickkeyIndex] = { item.object->GetFormID(), stack->extra->GetHealthPerc() };
        }
    return out;
}

ArrayID HotkeyArray(const std::array<Hotkey, kQuickkeys>& a_keys)
{
    std::scoped_lock lock(nvse::ArrayLock());
    std::vector<Element> rows;
    for (const auto& key : a_keys) {
        const Element form = key.form ? Element{ nvse::pure::FormRef{ key.form } } : Element{ 0.0 };
        rows.emplace_back(ArrayRef{ nvse::Arrays().FromValues({ form, static_cast<double>(key.health), 0.0 }) });
    }
    return nvse::Arrays().FromValues(rows);
}

std::optional<std::array<Hotkey, kQuickkeys>> HotkeysFromArray(ArrayID a_array)
{
    std::scoped_lock lock(nvse::ArrayLock());
    auto& arrays = nvse::Arrays();
    if (arrays.Size(a_array) != kQuickkeys) return std::nullopt;
    std::array<Hotkey, kQuickkeys> out;
    for (std::int32_t i = 0; i < kQuickkeys; ++i) {
        const auto* row = arrays.At(a_array, static_cast<double>(i));
        const auto* ref = row ? std::get_if<ArrayRef>(row) : nullptr;
        const auto* form = ref ? arrays.At(ref->id, 0.0) : nullptr;
        if (const auto* id = form ? std::get_if<nvse::pure::FormRef>(form) : nullptr) out[i].form = id->id;
    }
    return out;
}

// Favorites change through the Actor.MarkItemAsFavorite / UnmarkItemAsFavorite natives, so the Pip-Boy and the
// favorites wheel update as they do for any script.
using VMPtr = RE::BSTSmartPointer<RE::BSScript::IVirtualMachine>;

void DispatchFavorite(const VMPtr& a_vm, std::uint64_t a_player, RE::TESForm* a_item, std::int32_t a_slot)
{
    const RE::BSTThreadScrapFunction<bool(RE::BSScrapArray<RE::BSScript::Variable>&)> arguments{
        [a_vm, a_item, a_slot](RE::BSScrapArray<RE::BSScript::Variable>& out) {
            RE::BSScrapArray<RE::BSScript::Variable> values{ a_slot < 0 ? 1u : 2u };
            fusionframework::papyrus::PackForm(*a_vm, RE::BSScript::GetVMTypeID<RE::TESForm>(), a_item, values[0]);
            if (a_slot >= 0) values[1] = a_slot;
            out = std::move(values);
            return true;
        } };
    a_vm->DispatchMethodCall(a_player, "Actor", a_slot < 0 ? "UnmarkItemAsFavorite" : "MarkItemAsFavorite", arguments,
        RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>{});
}

void RestoreFavorites(const std::array<Hotkey, kQuickkeys>& a_keys)
{
    auto* player = RE::PlayerCharacter::GetSingleton();
    const auto* game = RE::GameVM::GetSingleton();
    const auto vm = game ? game->GetVM() : nullptr;
    if (!player || !vm) return;
    const auto handle = vm->GetObjectHandlePolicy().GetHandleForObject(static_cast<std::uint32_t>(player->GetFormType()), player);
    const auto current = CurrentHotkeys();
    for (const auto& key : current) {
        const bool kept = std::ranges::any_of(a_keys, [&](const Hotkey& k) { return k.form == key.form; });
        if (key.form && !kept) DispatchFavorite(vm, handle, RE::TESForm::GetFormByID(key.form), -1);
    }
    for (std::int32_t i = 0; i < kQuickkeys; ++i)
        if (auto* item = a_keys[i].form ? RE::TESForm::GetFormByID(a_keys[i].form) : nullptr; item && current[i].form != a_keys[i].form)
            DispatchFavorite(vm, handle, item, i);
}

// ---- Creature body parts: each FNV NIFZ part is one armor addon of the converted creature's skin -------------

// shortcut: the skin armor is edited in place, so bases sharing one skin (same converted body) change together;
// clone the skin per base if a mod toggles parts on one of several creatures sharing a body.
RE::TESObjectARMO* SkinOf(RE::TESNPC& a_npc)
{
    if (a_npc.formSkin) return a_npc.formSkin;
    auto* race = a_npc.GetFormRace();
    return race ? race->formSkin : nullptr;
}

bool AddonMatches(const RE::TESObjectARMA& a_addon, std::string_view a_stem)
{
    return std::ranges::any_of(a_addon.bipedModel, [&](const RE::BGSModelMaterialSwap& m) { return ld::ModelStem(m.GetModel()) == a_stem; });
}

std::mutex partLock;
std::map<std::pair<std::uint32_t, std::string>, RE::TESObjectARMO::ArmorAddon> removedParts;  // (skin, stem)

void Reset3DOf(const RE::TESNPC* a_npc)
{
    F4SE::GetTaskInterface()->AddTask([a_npc] {
        auto* processes = RE::ProcessLists::GetSingleton();
        if (!processes) return;
        for (auto* handles : { &processes->highActorHandles, &processes->middleHighActorHandles, &processes->middleLowActorHandles, &processes->lowActorHandles })
            for (const auto& handle : *handles)
                if (const auto actor = handle.get(); actor && actor->GetNPC() == a_npc && actor->Get3D()) actor->Reset3D(false, 0, true, 0);
    });
}

bool ToggleCreatureModel(Global, S a_model, std::int32_t a_enable, RE::TESNPC* a_npc)
{
    auto* skin = a_npc ? SkinOf(*a_npc) : nullptr;
    const auto stem = ld::ModelStem(a_model);
    if (!skin || stem.empty()) return false;
    std::scoped_lock lock(partLock);
    auto& parts = skin->modelArray;
    const auto present = std::ranges::find_if(parts, [&](const auto& p) { return p.armorAddon && AddonMatches(*p.armorAddon, stem); });
    const std::pair key{ skin->GetFormID(), stem };
    if (!a_enable) {
        if (present == parts.end()) return false;
        removedParts[key] = *present;
        parts.erase(present);
    } else {
        if (present != parts.end()) return false;
        RE::TESObjectARMO::ArmorAddon part{};
        if (const auto removed = removedParts.find(key); removed != removedParts.end()) {
            part = removed->second;
            removedParts.erase(removed);
        } else {
            // A part the base never listed: any loaded addon with that model, preferring the creature's race.
            auto* handler = RE::TESDataHandler::GetSingleton();
            if (!handler) return false;
            for (auto* addon : handler->GetFormArray<RE::TESObjectARMA>())
                if (addon && AddonMatches(*addon, stem) && (!part.armorAddon || addon->GetFormRace() == a_npc->GetFormRace())) part.armorAddon = addon;
            if (!part.armorAddon) return false;
        }
        parts.push_back(part);
    }
    Reset3DOf(a_npc);
    return true;
}

bool CreatureHasModel(Global, S a_model, RE::TESNPC* a_npc)
{
    auto* skin = a_npc ? SkinOf(*a_npc) : nullptr;
    const auto stem = ld::ModelStem(a_model);
    if (!skin || stem.empty()) return false;
    std::scoped_lock lock(partLock);
    return std::ranges::any_of(skin->modelArray, [&](const auto& p) { return p.armorAddon && AddonMatches(*p.armorAddon, stem); });
}

// ---- Vanity wheel: FNV's third-person mouse-wheel zoom is Fallout 4's POV-switch user event ------------------

RE::BSTSmartPointer<RE::BSInputEnableLayer> vanityLayer;
bool vanityDisabled{};

bool ToggleVanityWheel(Global, std::int32_t a_enable)
{
    const bool was = !vanityDisabled;
    if (a_enable < 0) return was;
    auto* manager = RE::BSInputEnableManager::GetSingleton();
    if (!manager || (!vanityLayer && (!manager->AllocateNewLayer(vanityLayer, "Fusion:JIP vanity wheel") || !vanityLayer))) return was;
    vanityDisabled = a_enable == 0;
    manager->EnableUserEvent(vanityLayer->layerID, RE::UserEvents::USER_EVENT_FLAG::kPOVSwitch, !vanityDisabled, RE::UserEvents::SENDER_ID::kScript);
    return was;
}

// ---- Teammates: FNV keeps teammates alive outside Hardcore; Fallout 4 does it with the essential / protected flags ----

std::mutex killableLock;
std::map<std::uint32_t, std::uint32_t> killable;  // actor -> its essential/protected bits before

bool ToggleTeammateKillable(Global, RE::Actor* a_actor, std::int32_t a_set)
{
    if (!a_actor) return false;
    using F = RE::Actor::BOOL_FLAGS;
    constexpr auto kMask = static_cast<std::uint32_t>(F::kEssential) | static_cast<std::uint32_t>(F::kProtected);
    std::scoped_lock lock(killableLock);
    const auto it = killable.find(a_actor->GetFormID());
    const bool was = it != killable.end();
    if (a_set < 0 || (a_set != 0) == was) return was;
    auto bits = a_actor->boolFlags.underlying();
    if (a_set) {
        killable.emplace(a_actor->GetFormID(), bits & kMask);
        bits &= ~kMask;
    } else {
        bits |= it->second;
        killable.erase(it);
    }
    a_actor->boolFlags = static_cast<F>(bits);
    return was;
}

// ---- Script disabling: unbinds every object of the script, rebinding them when it is enabled again -------------

std::mutex disabledLock;
std::map<std::string, std::vector<std::pair<std::uint64_t, RE::BSTSmartPointer<RE::BSScript::Object>>>, store::ILess> disabledScripts;

bool SetScriptDisabled(Global, S a_script, bool a_disable)
{
    const auto* game = RE::GameVM::GetSingleton();
    auto* vm = game ? static_cast<RE::BSScript::Internal::VirtualMachine*>(game->GetVM().get()) : nullptr;
    if (!vm || a_script.empty()) return false;
    std::scoped_lock lock(disabledLock);
    auto& bound = disabledScripts[a_script];
    if (!a_disable) {
        for (auto& [handle, object] : bound) vm->GetObjectBindPolicy().BindObject(object, handle);
        disabledScripts.erase(a_script);
        return true;
    }
    {
        RE::BSAutoLock scripts(vm->attachedScriptsLock);
        for (const auto& [handle, attached] : vm->attachedScripts)
            for (const auto& script : attached)
                if (auto* object = script.get(); object && object->GetTypeInfo() && store::IEquals(object->GetTypeInfo()->GetName(), a_script))
                    bound.emplace_back(handle, RE::BSTSmartPointer<RE::BSScript::Object>(object));
    }
    for (const auto& entry : bound) vm->GetObjectBindPolicy().UnbindObject(entry.second);
    return true;
}

thread_local std::string exportString;

const char* StoredString(std::uint32_t a_owner, std::string_view a_key)
{
    const auto value = store::Get().Get({ "FNVFormData", a_owner }, a_key);
    const auto* text = value ? std::get_if<std::string>(&*value) : nullptr;
    exportString = text ? *text : std::string();
    return exportString.c_str();
}
}

bool RegisterLaneD(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    vm.BindNativeMethod(kScript, "SaveHotkeys", +[](Global) {
        const auto keys = CurrentHotkeys();
        {
            std::scoped_lock lock(hotkeyLock);
            savedHotkeys = keys;
        }
        return HotkeyArray(keys);
    });
    vm.BindNativeMethod(kScript, "RestoreHotkeys", +[](Global, ArrayID a_array) {
        std::array<Hotkey, kQuickkeys> keys;
        if (a_array) {
            const auto read = HotkeysFromArray(a_array);
            if (!read) return false;
            keys = *read;
        } else {
            std::scoped_lock lock(hotkeyLock);
            keys = savedHotkeys;
        }
        RestoreFavorites(keys);
        return true;
    });
    vm.BindNativeMethod(kScript, "ToggleCreatureModel", ToggleCreatureModel);
    vm.BindNativeMethod(kScript, "CreatureHasModel", CreatureHasModel);
    vm.BindNativeMethod(kScript, "ToggleVanityWheel", ToggleVanityWheel);
    vm.BindNativeMethod(kScript, "ToggleTeammateKillable", ToggleTeammateKillable);
    vm.BindNativeMethod(kScript, "SetScriptDisabled", SetScriptDisabled);
    return true;
}
}

extern "C" __declspec(dllexport) const char* FusionPapyrus_GetLoadScreenTexture(std::uint32_t a_loadScreenFormID)
{
    return fusionpapyrus::jip::StoredString(a_loadScreenFormID, "LoadScreenTexture");
}

extern "C" __declspec(dllexport) std::uint32_t FusionPapyrus_GetMapMarkerReputation(std::uint32_t a_markerRefID)
{
    const auto value = fusionpapyrus::store::Get().Get({ "FNVFormData", a_markerRefID }, "MapMarkerRep");
    const auto* form = value ? std::get_if<fusionpapyrus::store::FormRef>(&*value) : nullptr;
    return form ? form->id : 0;
}

extern "C" __declspec(dllexport) const char* FusionPapyrus_GetMapMarkerIcon(std::uint32_t a_markerRefID)
{
    return fusionpapyrus::jip::StoredString(a_markerRefID, "MapMarkerIcon");
}

extern "C" __declspec(dllexport) std::int32_t FusionPapyrus_GetBaseKarma(std::uint32_t a_actorBaseFormID, std::int32_t a_default)
{
    const auto value = fusionpapyrus::store::Get().Get({ "FNVFormData", a_actorBaseFormID }, "BaseKarma");
    const auto* karma = value ? std::get_if<std::int32_t>(&*value) : nullptr;
    return karma ? *karma : a_default;
}

extern "C" __declspec(dllexport) std::int32_t FusionPapyrus_GetDisabledControlsHUDFlags()
{
    const auto value = fusionpapyrus::store::Get().Get({ "FNVFormData", 0 }, "DPCHUDFlags");
    const auto* flags = value ? std::get_if<std::int32_t>(&*value) : nullptr;
    return flags ? *flags : -1;
}
