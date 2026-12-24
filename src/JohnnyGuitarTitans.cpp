#include "pch.h"

#include "GameIDs.h"
#include "JohnnyGuitar.h"
#include "Titans.h"

// JohnnyGuitar commands New Vegas mods call. Behaviour follows JohnnyGuitar NVSE's commands; the
// code is ours.
namespace fusionpapyrus::titans {
namespace {
using Global = std::monostate;

// FNV alternate textures are material swaps on the converted models. aiFemale picks the male (0) or female (1)
// models: the world model and every addon's biped and first-person models lose their swap. shortcut: the porting tool
// folds all of a model's FNV alternate textures into one swap, so any aiIndex clears the whole swap; split it per
// index if a mod clears single textures it relies on keeping others.
void ClearArmorAltTexture(Global, RE::TESForm* a_armor, std::int32_t a_female, std::int32_t)
{
    auto* base = BaseOf(a_armor);
    auto* armor = base ? base->As<RE::TESObjectARMO>() : nullptr;
    if (!armor || a_female < 0 || a_female > 1) return;
    armor->worldModel[a_female].swapForm = nullptr;
    for (const auto& addon : armor->modelArray)
        if (addon.armorAddon) {
            addon.armorAddon->bipedModel[a_female].swapForm = nullptr;
            addon.armorAddon->bipedModel1stPerson[a_female].swapForm = nullptr;
        }
    RefreshWearers(armor);
}

// FNV draws a weapon without a first-person static with its world model; Fallout 4 converted weapons draw one
// first-person model for every mod combination, so combination 0 sets it (None = the weapon's world model) and the
// others change nothing. Session only, as JohnnyGuitar.
void SetWeapon1stPersonModel(Global, RE::TESForm* a_weapon, std::int32_t a_mods, RE::TESForm* a_static)
{
    auto* base = BaseOf(a_weapon);
    auto* weapon = base ? base->As<RE::TESObjectWEAP>() : nullptr;
    if (!weapon || a_mods != 0 || !weapon->firstPersonModel) return;
    auto* model = a_static ? RE::fallout_cast<RE::TESModel*>(a_static) : static_cast<RE::TESModel*>(weapon);
    if (!model) return;
    // shortcut: a weapon converted without a first-person model (no MOD4) is skipped; allocate a model component if
    // a mod gives one to such a weapon.
    weapon->firstPersonModel->SetModel(model->GetModel());
    RefreshWearers(weapon);
}

float GetRunSpeed(Global, RE::Actor* a_actor)
{
    static REL::Relocation<float (*)(const RE::Actor*)> runSpeed{ ids::ActorGetRunSpeed };
    return a_actor ? runSpeed(a_actor) : 0.0f;
}

// aiFlag is FNV's RACE flag mask (1 playable, 2 child), tested on the Fallout 4 race's flags.
bool GetRaceFlag(Global, RE::TESForm* a_race, std::int32_t a_flag)
{
    auto* race = a_race ? a_race->As<RE::TESRace>() : nullptr;
    const auto mask = pure::Fo4RaceFlags(static_cast<std::uint32_t>(a_flag));
    return race && mask && (static_cast<std::uint32_t>(race->data.flags) & mask) != 0;
}

void RemoveScopeModelPath(Global, RE::TESForm* a_weapon)
{
    auto* base = BaseOf(a_weapon);
    if (auto* weapon = base ? base->As<RE::TESObjectWEAP>() : nullptr) SetScopeModel(*weapon, {});
}
}

bool RegisterJohnnyGuitar(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    using johnnyguitar::kScript;
    vm.BindNativeMethod(kScript, "ClearArmorAltTexture", ClearArmorAltTexture);
    vm.BindNativeMethod(kScript, "SetWeapon1stPersonModel", SetWeapon1stPersonModel);
    vm.BindNativeMethod(kScript, "GetRunSpeed", GetRunSpeed);
    vm.BindNativeMethod(kScript, "GetRaceFlag", GetRaceFlag);
    vm.BindNativeMethod(kScript, "RemoveScopeModelPath", RemoveScopeModelPath);
    spdlog::info("Fusion:JohnnyGuitar armor, weapon and actor natives bound");
    return true;
}
}
