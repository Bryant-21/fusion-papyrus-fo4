#include "pch.h"

#include "FO76.h"
#include "FO76Providers.h"
#include "fusionpapyrus/Providers.h"

#include <mutex>

namespace fusionpapyrus::fo76 {
namespace {
using Global = std::monostate;
namespace providers = fusionpapyrus::providers;

template <class Table>
const Table* Provider(const char* a_name)
{
    return providers::Find<Table>(a_name);
}

bool IsPlayer(const RE::TESForm* a_form)
{
    return a_form && a_form == RE::PlayerCharacter::GetSingleton();
}

// shortcut: registrations live for the process, not the save; a script registers again after a load. Upgrade by
// saving (handle, script, challenge) through fusionframework::cosave (Serialization.h) once a script relies on it.
struct ChallengeRegistration
{
    RE::BSTSmartPointer<RE::BSScript::Object> script;
    std::uint32_t challenge;  // FormID, 0 for every challenge
};
std::mutex challengeMutex;
std::vector<ChallengeRegistration> challengeRegistrations;

void OnChallengeCompleted(std::uint32_t a_objectID)
{
    std::vector<ChallengeRegistration> targets;
    {
        std::lock_guard lock(challengeMutex);
        for (const auto& registration : challengeRegistrations) {
            if (!registration.challenge || (registration.challenge & 0xFFFFFF) == (a_objectID & 0xFFFFFF))
                targets.push_back(registration);
        }
    }
    const auto* game = RE::GameVM::GetSingleton();
    const auto vm = game ? game->GetVM() : nullptr;
    if (!vm || targets.empty()) return;
    for (const auto& target : targets) {
        auto* challenge = target.challenge ? RE::TESForm::GetFormByID(target.challenge) : nullptr;
        const RE::BSTThreadScrapFunction<bool(RE::BSScrapArray<RE::BSScript::Variable>&)> arguments{
            [vm, challenge](RE::BSScrapArray<RE::BSScript::Variable>& out) {
                RE::BSScrapArray<RE::BSScript::Variable> values{ 2 };
                if (challenge) fusionframework::papyrus::PackForm(*vm, RE::BSScript::GetVMTypeID<RE::TESForm>(), challenge, values[0]);
                fusionframework::papyrus::PackForm(*vm, RE::BSScript::GetVMTypeID<RE::Actor>(), RE::PlayerCharacter::GetSingleton(), values[1]);
                out = std::move(values);
                return true;
            } };
        vm->DispatchMethodCall(target.script, "OnChallengeComplete", arguments, RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>{});
    }
}

bool SpellTarget(RE::TESObjectREFR* a_ref, RE::TESForm* a_item)
{
    auto* actor = a_ref ? a_ref->As<RE::Actor>() : nullptr;
    auto* effects = actor && a_item ? static_cast<RE::MagicTarget*>(actor)->GetActiveEffectList() : nullptr;
    if (!effects) return false;
    for (const auto& effect : effects->data) {
        if (effect && effect->spell == a_item &&
            !effect->flags.any(RE::ActiveEffect::Flags::kDispelled, RE::ActiveEffect::Flags::kInactive))
            return true;
    }
    return false;
}
}

void SubscribeChallenges(const FusionPapyrus_Challenges* a_table)
{
    if (FUSIONPAPYRUS_PROVIDER_HAS(a_table, subscribe) && a_table->subscribe) a_table->subscribe(OnChallengeCompleted);
}

bool RegisterProviders(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;

    // Actor
    vm.BindNativeMethod(kScript, "CollectPowerArmor", +[](Global, RE::Actor* a_actor, RE::TESObjectREFR* a_frame) {
        const auto* table = Provider<FusionPapyrus_PowerArmor>(providers::kPowerArmor);
        if (FUSIONPAPYRUS_PROVIDER_HAS(table, collect) && table->collect && a_actor && a_frame) table->collect(a_actor, a_frame);
    }, false);
    vm.BindNativeMethod(kScript, "RepairEquippedArmorCondition", +[](Global, RE::Actor* a_actor, std::int32_t a_biped, float a_percent) {
        const auto* table = Provider<FusionPapyrus_Condition>(providers::kCondition);
        return FUSIONPAPYRUS_PROVIDER_HAS(table, repairEquippedArmor) && table->repairEquippedArmor && a_actor &&
               table->repairEquippedArmor(a_actor, a_biped, a_percent);
    }, false);
    vm.BindNativeMethod(kScript, "RepairEquippedWeaponCondition", +[](Global, RE::Actor* a_actor, std::int32_t a_index, float a_percent) {
        const auto* table = Provider<FusionPapyrus_Condition>(providers::kCondition);
        return FUSIONPAPYRUS_PROVIDER_HAS(table, repairEquippedWeapon) && table->repairEquippedWeapon && a_actor &&
               table->repairEquippedWeapon(a_actor, a_index, a_percent);
    }, false);

    // Debug
    vm.BindNativeMethod(kScript, "AutoTestGetCurrentWeaponLevel", +[](Global) -> std::int32_t {
        const auto* table = Provider<FusionPapyrus_ItemLevels>(providers::kItemLevels);
        auto* player = RE::PlayerCharacter::GetSingleton();
        return FUSIONPAPYRUS_PROVIDER_HAS(table, equippedWeaponLevel) && table->equippedWeaponLevel && player ?
                   table->equippedWeaponLevel(player) : 0;
    }, false);
    vm.BindNativeMethod(kScript, "GetInstanceLevelOfPlayerWeapons", +[](Global, RE::Actor* a_target) {
        std::vector<std::int32_t> levels;
        const auto* table = Provider<FusionPapyrus_ItemLevels>(providers::kItemLevels);
        if (!FUSIONPAPYRUS_PROVIDER_HAS(table, weaponLevels) || !table->weaponLevels || !a_target) return levels;
        levels.resize(table->weaponLevels(a_target, nullptr, 0));
        levels.resize(table->weaponLevels(a_target, levels.data(), static_cast<std::uint32_t>(levels.size())));
        return levels;
    }, false);

    // ObjectReference
    vm.BindNativeMethod(kScript, "GetKeypadCodeLength", +[](Global, RE::TESObjectREFR* a_keypad) -> std::int32_t {
        const auto* table = Provider<FusionPapyrus_Keypad>(providers::kKeypad);
        return FUSIONPAPYRUS_PROVIDER_HAS(table, codeLength) && table->codeLength && a_keypad ? table->codeLength(a_keypad) : 0;
    });
    vm.BindNativeMethod(kScript, "IsInNukeZone", +[](Global, RE::TESObjectREFR* a_ref) {
        const auto* table = Provider<FusionPapyrus_NukeZones>(providers::kNukeZones);
        return FUSIONPAPYRUS_PROVIDER_HAS(table, isInNukeZone) && table->isInNukeZone && a_ref && table->isInNukeZone(a_ref);
    });
    vm.BindNativeMethod(kScript, "IsSpellTarget", +[](Global, RE::TESObjectREFR* a_ref, RE::TESForm* a_item) { return SpellTarget(a_ref, a_item); });
    // Internal helper behind the abIncludeStash parameters: the stash box when akRef is the player and the flag is set.
    vm.BindNativeMethod(kScript, "InternalStash", +[](Global, RE::TESObjectREFR* a_ref, bool a_include) -> RE::TESObjectREFR* {
        const auto* table = Provider<FusionPapyrus_Stash>(providers::kStash);
        if (!a_include || !IsPlayer(a_ref) || !FUSIONPAPYRUS_PROVIDER_HAS(table, stash) || !table->stash) return nullptr;
        auto* stash = table->stash();
        return stash != a_ref ? stash : nullptr;
    });

    // Player
    vm.BindNativeMethod(kScript, "ShowSelfieMenu", +[](Global) {
        const auto* table = Provider<FusionPapyrus_PhotoMode>(providers::kPhotoMode);
        if (FUSIONPAPYRUS_PROVIDER_HAS(table, open) && table->open) table->open();
    });

    // ScriptObject
    // Takes the script as Var: CommonLibF4 cannot bind a ScriptObject parameter (no type info for the smart pointer).
    vm.BindNativeMethod(kScript, "InternalChallengeEvent",
        +[](Global, const RE::BSScript::Variable* a_script, RE::TESForm* a_challenge, std::int32_t a_mode) {
            if (!a_script || !a_script->is<RE::BSScript::Object>()) return;
            const auto script = RE::BSScript::get<RE::BSScript::Object>(*a_script);
            if (!script) return;
            const auto id = a_challenge ? a_challenge->GetFormID() : 0;
            std::lock_guard lock(challengeMutex);
            std::erase_if(challengeRegistrations, [&](const auto& r) { return r.script == script && (a_mode == 2 || r.challenge == id); });
            if (a_mode == 1) challengeRegistrations.push_back({ script, id });
        });

    spdlog::info("Fusion:FO76 provider natives bound");
    return true;
}
}
