#include "pch.h"

#include "Item.h"
#include "LaneAM.h"
#include "NVSE.h"
#include "Store.h"

// xNVSE / JIP LN commands New Vegas mods call on weapons and lists. Behaviour follows xNVSE's and
// JIP LN's commands; the code is ours. Repair lists and weapon skills have no Fallout 4 field: they are Fusion:Store
// values (mod "FNVFormData", owner = the base item, saved in the co-save) that B21_CND and Legends read.
namespace fusionpapyrus::nvse {
namespace {
using Global = std::monostate;
constexpr std::string_view kStoreMod = "FNVFormData";
constexpr std::string_view kRepairListKey = "RepairList";
constexpr std::string_view kWeaponSkillKey = "WeaponSkill";
constexpr std::string_view kRequiredSkillKey = "WeaponRequiredSkill";

// xNVSE item arguments: an item, a reference (its base) or an actor (its equipped weapon).
RE::TESForm* ItemOf(RE::TESForm* a_form)
{
    if (auto* actor = a_form ? a_form->As<RE::Actor>() : nullptr) return gameplay::EquippedWeapon(actor);
    auto* ref = a_form ? a_form->As<RE::TESObjectREFR>() : nullptr;
    return ref ? ref->GetObjectReference() : a_form;
}

bool SetStored(RE::TESForm* a_item, std::string_view a_key, store::Value a_value)
{
    auto* item = ItemOf(a_item);
    return item && store::Get().Set({ kStoreMod, item->GetFormID() }, a_key, std::move(a_value));
}

std::optional<std::int32_t> StoredInt(RE::TESFormID a_owner, std::string_view a_key)
{
    const auto value = store::Get().Get({ kStoreMod, a_owner }, a_key);
    const auto* number = value ? std::get_if<std::int32_t>(&*value) : nullptr;
    return number ? std::optional(*number) : std::nullopt;
}

// Removes a_form from the list's record entries; FormList.RemoveAddedForm handles the script-added ones.
bool ListRemoveBaseForm(Global, RE::BGSListForm* a_list, RE::TESForm* a_form)
{
    if (!a_list || !a_form) return false;
    const auto it = std::ranges::find(a_list->arrayOfForms, a_form);
    if (it == a_list->arrayOfForms.end()) return false;
    a_list->arrayOfForms.erase(it);
    return true;
}
}

std::optional<std::int32_t> WeaponSkillOverride(RE::TESFormID a_weapon) { return StoredInt(a_weapon, kWeaponSkillKey); }

bool RegisterLaneAM(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    vm.BindNativeMethod(kScript, "SetRepairList", +[](Global, RE::BGSListForm* a_list, RE::TESForm* a_item) {
        return a_list && SetStored(a_item, kRepairListKey, store::FormRef{ a_list->GetFormID() });
    });
    vm.BindNativeMethod(kScript, "SetWeaponSkill", +[](Global, std::int32_t a_skill, RE::TESForm* a_item) {
        return SetStored(a_item, kWeaponSkillKey, a_skill);
    });
    vm.BindNativeMethod(kScript, "SetWeaponRequiredSkill", +[](Global, std::int32_t a_skill, RE::TESForm* a_item) {
        return SetStored(a_item, kRequiredSkillKey, a_skill);
    });
    vm.BindNativeMethod(kScript, "ListRemoveBaseForm", ListRemoveBaseForm);
    return true;
}
}

extern "C" __declspec(dllexport) std::uint32_t FusionPapyrus_GetRepairList(std::uint32_t a_itemFormID)
{
    const auto value = fusionpapyrus::store::Get().Get({ fusionpapyrus::nvse::kStoreMod, a_itemFormID }, fusionpapyrus::nvse::kRepairListKey);
    const auto* form = value ? std::get_if<fusionpapyrus::store::FormRef>(&*value) : nullptr;
    return form ? form->id : 0;
}

extern "C" __declspec(dllexport) std::int32_t FusionPapyrus_GetWeaponSkill(std::uint32_t a_weaponFormID, std::int32_t a_default)
{
    return fusionpapyrus::nvse::StoredInt(a_weaponFormID, fusionpapyrus::nvse::kWeaponSkillKey).value_or(a_default);
}

extern "C" __declspec(dllexport) std::int32_t FusionPapyrus_GetWeaponRequiredSkill(std::uint32_t a_weaponFormID, std::int32_t a_default)
{
    return fusionpapyrus::nvse::StoredInt(a_weaponFormID, fusionpapyrus::nvse::kRequiredSkillKey).value_or(a_default);
}
