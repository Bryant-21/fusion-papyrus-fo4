#pragma once

#include "TitansPure.h"

// The FNV armor, weapon, actor and form commands New Vegas mods call, split by namespace
// (src/JIPTitans.cpp, src/NVSETitans.cpp, src/JohnnyGuitarTitans.cpp). Shared helpers live in JIPTitans.cpp.
namespace fusionpapyrus::titans {
bool RegisterJIP(RE::BSScript::IVirtualMachine* a_vm);
bool RegisterNVSE(RE::BSScript::IVirtualMachine* a_vm);
bool RegisterJohnnyGuitar(RE::BSScript::IVirtualMachine* a_vm);
// Plugin load: the explosion camera-shake and description hooks.
void Install();
// kPostLoadGame / kNewGame: the loaded save's armor model edits over the forms' own models.
void ReapplyFormEdits();

// The FNVFormData catalog entry of a form (loaded on first use), or nullptr.
const pure::FormData* CatalogData(const RE::TESForm* a_form);
// The FNV creature type (pure::CreatureTypeFromKeywords codes) of an actor, reference or NPC base: the catalog's, else
// from the actor-type keywords of the base and its race; -1 for people and non-actors.
std::int32_t CreatureTypeOf(RE::TESForm* a_form);
// The first existing mesh of pure::MeshCandidates, relative to Data\Meshes (the path as given when none exists).
std::string ResolveMesh(std::string_view a_path);
// Rebuilds the loaded 3D of every actor wearing / holding a_item (next frame, once per batch of calls).
void RefreshWearers(const RE::TESForm* a_item);
// Loaded actors: the player and every actor in a process list.
std::vector<RE::Actor*> LoadedActors();
RE::TESForm* BaseOf(RE::TESForm* a_form);
// The addon holding a converted FNV armor's own biped model (pure::PrimaryAddon), or nullptr.
RE::TESObjectARMA* PrimaryAddonOf(RE::TESObjectARMO& a_armor);
// The weapon's FNV flag word 1 (DNAM Flags1) or 2 (Flags2) as GetWeaponFlags1 / 2 read it.
std::int32_t FnvWeaponFlagsWord(const RE::TESObjectWEAP& a_weapon, int a_word);
// The weapon's FNV scope model path: what SetScopeModelPath / RemoveScopeModelPath ("" ) set this session, else the
// catalog's. Session only, as xNVSE / JohnnyGuitar.
std::string ScopeModel(const RE::TESObjectWEAP& a_weapon);
void SetScopeModel(const RE::TESObjectWEAP& a_weapon, std::string a_path);
}
