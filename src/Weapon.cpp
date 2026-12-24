#include "pch.h"

#include "Item.h"
#include "Weapon.h"

namespace fusionpapyrus::gameplay::weapons {
namespace {
using WeaponData = RE::TESObjectWEAP::InstanceData;

// Fallout4.esm ActionReload (AACT); the same action the reload key and PlayIdleAction run.
inline constexpr RE::TESFormID kActionReload = 0x00004A56;

// The weapon instance's data: the stack's instance data, else the base form's (unmodded weapons have none).
template <class T, class F>
T Stat(RE::TESObjectREFR* a_ref, RE::TESForm* a_item, std::int32_t a_index, T a_default, F&& a_get)
{
    T result = a_default;
    WithStack(a_ref, a_item, a_index, [&](RE::BGSInventoryItem& a_entry, std::uint32_t a_stackID, auto&) {
        auto* weapon = a_entry.object->As<RE::TESObjectWEAP>();
        if (!weapon) return;
        auto* data = static_cast<const WeaponData*>(a_entry.GetInstanceData(a_stackID));
        result = a_get(data ? *data : static_cast<const WeaponData&>(weapon->weaponData));
    });
    return result;
}

// The actor's equipped gun and its live instance data (shared with its inventory stack).
struct Equipped
{
    RE::TESObjectWEAP* weapon{ nullptr };
    WeaponData*        data{ nullptr };
};

Equipped EquippedGun(RE::Actor* a_actor)
{
    if (!a_actor) return {};
    RE::BGSObjectInstance equipped{ nullptr, nullptr };
    a_actor->GetEquippedItem(&equipped, RE::BGSEquipIndex{ 0 });
    auto* weapon = equipped.object ? equipped.object->As<RE::TESObjectWEAP>() : nullptr;
    if (!weapon || !weapon->IsGunWeapon()) return {};
    auto* data = equipped.instanceData ? static_cast<WeaponData*>(equipped.instanceData.get()) : &weapon->weaponData;
    return { weapon, data };
}

bool QueueOnActor(RE::Actor* a_actor, std::function<void(RE::Actor&)> a_task)
{
    if (!EquippedGun(a_actor).weapon) return false;
    const auto handle = a_actor->GetHandle();
    F4SE::GetTaskInterface()->AddTask([handle, task = std::move(a_task)] {
        const auto ref = handle.get();
        if (auto* actor = ref ? ref->As<RE::Actor>() : nullptr) task(*actor);
    });
    return true;
}

void PlayReload(RE::Actor& a_actor)
{
    auto* form = RE::TESForm::GetFormByID(kActionReload);
    if (!form || form->GetFormType() != RE::ENUM_FORM_ID::kAACT) return;
    a_actor.PerformAction(reinterpret_cast<RE::BGSAction*>(form), nullptr);
}
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    using Ref = RE::TESObjectREFR*;
    using Item = RE::TESForm*;
    using Index = std::int32_t;

    // Instance stats: (container, weapon, index); the defaults (None, -1) mean the actor's equipped weapon.
    vm.BindNativeMethod(kScript, "GetAmmo", +[](Global, Ref a_ref, Item a_item, Index a_index) -> RE::TESAmmo* {
        auto* actor = a_ref ? a_ref->As<RE::Actor>() : nullptr;
        const auto gun = EquippedGun(actor);
        if (a_index < 0 && gun.weapon && (!a_item || a_item == gun.weapon)) {
            // The process ammo is what the gun actually loads; it follows OMODs that swap the ammo.
            if (auto* loaded = actor->GetCurrentAmmo(RE::BGSEquipIndex{ 0 })) return loaded;
        }
        return Stat<RE::TESAmmo*>(a_ref, a_item, a_index, nullptr, [](const WeaponData& a_data) { return a_data.ammo; });
    });
    vm.BindNativeMethod(kScript, "GetClipSize", +[](Global, Ref a_ref, Item a_item, Index a_index) {
        return Stat<std::int32_t>(a_ref, a_item, a_index, 0, [](const WeaponData& a_data) { return static_cast<std::int32_t>(a_data.ammoCapacity); });
    });
    vm.BindNativeMethod(kScript, "GetAttackDamage", +[](Global, Ref a_ref, Item a_item, Index a_index) {
        return Stat<std::int32_t>(a_ref, a_item, a_index, 0, [](const WeaponData& a_data) { return static_cast<std::int32_t>(a_data.attackDamage); });
    });
    vm.BindNativeMethod(kScript, "GetMinRange", +[](Global, Ref a_ref, Item a_item, Index a_index) {
        return Stat(a_ref, a_item, a_index, 0.0f, [](const WeaponData& a_data) { return a_data.minRange; });
    });
    vm.BindNativeMethod(kScript, "GetMaxRange", +[](Global, Ref a_ref, Item a_item, Index a_index) {
        return Stat(a_ref, a_item, a_index, 0.0f, [](const WeaponData& a_data) { return a_data.maxRange; });
    });
    vm.BindNativeMethod(kScript, "GetSpeed", +[](Global, Ref a_ref, Item a_item, Index a_index) {
        return Stat(a_ref, a_item, a_index, 0.0f, [](const WeaponData& a_data) { return a_data.speed; });
    });
    vm.BindNativeMethod(kScript, "GetAttackDelay", +[](Global, Ref a_ref, Item a_item, Index a_index) {
        return Stat(a_ref, a_item, a_index, 0.0f, [](const WeaponData& a_data) { return a_data.attackDelaySec; });
    });
    vm.BindNativeMethod(kScript, "GetReloadSpeed", +[](Global, Ref a_ref, Item a_item, Index a_index) {
        return Stat(a_ref, a_item, a_index, 0.0f, [](const WeaponData& a_data) { return a_data.reloadSpeed; });
    });
    vm.BindNativeMethod(kScript, "GetAPCost", +[](Global, Ref a_ref, Item a_item, Index a_index) {
        return Stat(a_ref, a_item, a_index, 0.0f, [](const WeaponData& a_data) { return a_data.attackActionPointCost; });
    });
    vm.BindNativeMethod(kScript, "GetCritMultiplier", +[](Global, Ref a_ref, Item a_item, Index a_index) {
        return Stat(a_ref, a_item, a_index, 0.0f, [](const WeaponData& a_data) { return a_data.criticalDamageMult; });
    });
    vm.BindNativeMethod(kScript, "IsAutomatic", +[](Global, Ref a_ref, Item a_item, Index a_index) {
        return Stat(a_ref, a_item, a_index, false, [](const WeaponData& a_data) { return pure::IsAutomaticFlags(static_cast<std::uint32_t>(std::to_underlying(a_data.flags.get()))); });
    });

    // Equipped gun of an actor.
    vm.BindNativeMethod(kScript, "GetAmmoInClip", +[](Global, RE::Actor* a_actor) {
        return EquippedGun(a_actor).weapon ? static_cast<std::int32_t>(a_actor->GetCurrentAmmoCount(RE::BGSEquipIndex{ 0 })) : 0;
    });
    vm.BindNativeMethod(kScript, "SetAmmoInClip", +[](Global, RE::Actor* a_actor, std::int32_t a_count) {
        const auto count = static_cast<std::uint32_t>(std::max(a_count, 0));
        return QueueOnActor(a_actor, [count](RE::Actor& a_target) { a_target.SetCurrentAmmoCount(RE::BGSEquipIndex{ 0 }, count); });
    });
    vm.BindNativeMethod(kScript, "Reload", +[](Global, RE::Actor* a_actor) {
        return QueueOnActor(a_actor, [](RE::Actor& a_target) { PlayReload(a_target); });
    });
    vm.BindNativeMethod(kScript, "ReloadInstant", +[](Global, RE::Actor* a_actor) {
        return QueueOnActor(a_actor, [](RE::Actor& a_target) {
            const auto gun = EquippedGun(&a_target);
            if (!gun.weapon) return;
            const RE::BGSObjectInstanceT<RE::TESObjectWEAP> instance{ gun.weapon, gun.data == &gun.weapon->weaponData ? nullptr : gun.data };
            // ReloadWeapon is what a finished reload animation runs (ReloadCompleteHandler), the engine's ammo rules included.
            // A charging reload (laser musket) adds one round per call, like one crank, so repeat until the count stops rising.
            auto loaded = a_target.GetCurrentAmmoCount(RE::BGSEquipIndex{ 0 });
            while (a_target.ReloadWeapon(instance, RE::BGSEquipIndex{ 0 }) && gun.data->flags.all(RE::WEAPON_FLAGS::kChargingReload)) {
                const auto now = a_target.GetCurrentAmmoCount(RE::BGSEquipIndex{ 0 });
                if (now <= loaded) break;
                loaded = now;
            }
        });
    });
    vm.BindNativeMethod(kScript, "SetEquippedAmmo", +[](Global, RE::Actor* a_actor, RE::TESAmmo* a_ammo) {
        const auto gun = EquippedGun(a_actor);
        // Without instance data the write would change the base form for every copy of the weapon.
        if (!a_ammo || !gun.data || gun.data == &gun.weapon->weaponData) return false;
        return QueueOnActor(a_actor, [a_ammo](RE::Actor& a_target) {
            const auto current = EquippedGun(&a_target);
            if (!current.data || current.data == &current.weapon->weaponData) return;
            current.data->ammo = a_ammo;
            a_target.SetCurrentAmmo(RE::BGSEquipIndex{ 0 }, a_ammo);
            // Loaded rounds stay in the inventory (the clip is only a count), so emptying it loses nothing.
            a_target.SetCurrentAmmoCount(RE::BGSEquipIndex{ 0 }, 0);
            PlayReload(a_target);
        });
    });

    spdlog::info("Fusion:Weapons natives bound");
    return true;
}
}
