#pragma once

// xNVSE / JIP LN commands New Vegas mods call on weapons and lists.
namespace fusionpapyrus::jip {
bool RegisterLaneAM(RE::BSScript::IVirtualMachine* a_vm);
}
namespace fusionpapyrus::nvse {
bool RegisterLaneAM(RE::BSScript::IVirtualMachine* a_vm);
// A SetWeaponSkill / SetWeaponRequiredSkill override of the weapon (Fusion:Store mod "FNVFormData"), else nullopt.
std::optional<std::int32_t> WeaponSkillOverride(RE::TESFormID a_weapon);
}

// Runtime values for the mods that consume FNV item data (B21_CND repair donors, a skill mod's weapon
// skills). Each reads Fusion:Store mod "FNVFormData" (owner = the base item); any thread.
// The FormList SetRepairList gave the item, 0 when none (then the porting tool's FNVFormData "RepairList" applies).
extern "C" __declspec(dllexport) std::uint32_t FusionPapyrus_GetRepairList(std::uint32_t a_itemFormID);
// The FNV skill actor value (32 Barter .. 45 Unarmed) SetWeaponSkill gave the weapon, a_default when none.
extern "C" __declspec(dllexport) std::int32_t FusionPapyrus_GetWeaponSkill(std::uint32_t a_weaponFormID, std::int32_t a_default);
// The skill requirement SetWeaponRequiredSkill gave the weapon, a_default when none.
extern "C" __declspec(dllexport) std::int32_t FusionPapyrus_GetWeaponRequiredSkill(std::uint32_t a_weaponFormID, std::int32_t a_default);
