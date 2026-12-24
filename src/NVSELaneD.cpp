#include "pch.h"

#include "GameIDs.h"
#include "LaneD.h"
#include "LaneDPure.h"
#include "NVSE.h"
#include "Store.h"
#include "fusionframework/Hooks.h"

// xNVSE commands Fallout 4 has no Papyrus for: weapon type and ammo use, locks, crosshair, AI packages, form flags,
// stack counts, item health and script attachment. Behaviour follows xNVSE's commands; the code is ours.
namespace fusionpapyrus::nvse {
namespace {
using Global = std::monostate;
using S = std::string;
namespace ld = laned::pure;

constexpr std::string_view kStoreMod = "FNVFormData";
constexpr std::string_view kAmmoUseKey = "WeaponAmmoUse";

RE::TESObjectWEAP* EquippedWeapon(RE::Actor& a_actor)
{
    auto* process = a_actor.currentProcess;
    auto* middle = process ? process->middleHigh : nullptr;
    if (!middle) return nullptr;
    RE::BSAutoLock lock(middle->equippedItemsLock);
    for (const auto& item : middle->equippedItems)
        if (auto* object = item.item.object; object && object->Is(RE::ENUM_FORM_ID::kWEAP)) return static_cast<RE::TESObjectWEAP*>(object);
    return nullptr;
}

// xNVSE item arguments take a base form or a reference (its base); for weapon commands an actor means its weapon.
RE::TESObjectWEAP* WeaponOf(RE::TESForm* a_form)
{
    if (!a_form) return nullptr;
    if (auto* actor = a_form->As<RE::Actor>()) return EquippedWeapon(*actor);
    if (auto* ref = a_form->As<RE::TESObjectREFR>()) a_form = ref->GetObjectReference();
    return a_form ? a_form->As<RE::TESObjectWEAP>() : nullptr;
}

RE::TESForm* BaseOf(RE::TESForm* a_form)
{
    auto* ref = a_form ? a_form->As<RE::TESObjectREFR>() : nullptr;
    return ref ? ref->GetObjectReference() : a_form;
}

bool HasKeyword(RE::TESObjectWEAP& a_weapon, std::initializer_list<std::string_view> a_editorIDs)
{
    return std::ranges::any_of(a_editorIDs, [&](std::string_view a_id) { return a_weapon.HasKeywordString(a_id); });
}

std::int32_t AmmoUse(std::uint32_t a_weapon)
{
    const auto value = store::Get().Get({ kStoreMod, a_weapon }, kAmmoUseKey);
    const auto* count = value ? std::get_if<std::int32_t>(&*value) : nullptr;
    return count ? *count : 1;
}

// Actor::UseAmmo (vtable slot 0xF0, PlayerCharacter overrides it): FNV's ammo use is rounds per shot.
template <class T>
struct UseAmmoHook
{
    static std::uint32_t Thunk(RE::Actor* a_actor, const RE::BGSObjectInstanceT<RE::TESObjectWEAP>& a_weapon, RE::BGSEquipIndex a_index, std::uint32_t a_shots)
    {
        const auto use = a_weapon.object ? AmmoUse(a_weapon.object->GetFormID()) : 1;
        if (use <= 0) return 0;
        return original(a_actor, a_weapon, a_index, a_shots * static_cast<std::uint32_t>(use));
    }
    static inline REL::Relocation<decltype(&Thunk)> original;
    static void Install()
    {
        REL::Relocation<std::uintptr_t> vtable{ T::VTABLE[0] };
        original = vtable.write_vfunc(0xF0, &Thunk);
    }
};

// FNV's per-weapon limb damage multiplier scales the limb damage Fallout 4 puts on the hit (HitData::targetedLimbDamage,
// filled by HitData::SetTargetedLimb from CombatFormulas::CalcTargetedLimbDamage).
constexpr std::string_view kLimbMultKey = "WeaponLimbDamageMult";
using SetTargetedLimbFn = void (*)(RE::HitData*, RE::Projectile*);
SetTargetedLimbFn originalSetTargetedLimb;

void SetTargetedLimb(RE::HitData* a_hit, RE::Projectile* a_projectile)
{
    originalSetTargetedLimb(a_hit, a_projectile);
    auto* weapon = a_hit ? a_hit->weapon.object : nullptr;
    if (!weapon) return;
    const auto value = store::Get().Get({ kStoreMod, weapon->GetFormID() }, kLimbMultKey);
    if (const auto* mult = value ? std::get_if<double>(&*value) : nullptr) a_hit->targetedLimbDamage *= static_cast<float>(*mult);
}

// Papyrus VM script attachment: FNV forms carry one SCPT, Fallout 4 binds any number of script objects to a handle.
RE::BSScript::Internal::VirtualMachine* VM()
{
    const auto* game = RE::GameVM::GetSingleton();
    return game ? static_cast<RE::BSScript::Internal::VirtualMachine*>(game->GetVM().get()) : nullptr;
}

std::uint64_t HandleOf(RE::BSScript::Internal::VirtualMachine& a_vm, const RE::TESForm& a_form)
{
    return a_vm.GetObjectHandlePolicy().GetHandleForObject(static_cast<std::uint32_t>(a_form.GetFormType()), &a_form);
}

std::vector<RE::BSTSmartPointer<RE::BSScript::Object>> Attached(RE::TESForm* a_form)
{
    std::vector<RE::BSTSmartPointer<RE::BSScript::Object>> out;
    auto* vm = VM();
    if (!vm || !a_form) return out;
    const auto handle = HandleOf(*vm, *a_form);
    RE::BSAutoLock lock(vm->attachedScriptsLock);
    if (const auto it = vm->attachedScripts.find(handle); it != vm->attachedScripts.end())
        for (const auto& script : it->second)
            if (auto* object = script.get()) out.emplace_back(object);
    return out;
}

// ---- Saved base / reference edits --------------------------------------------------------------------------------
// The engine does not save a lock's key or a base's package list, so SetOpenKey / RemoveAllPackages keep their edit in
// Fusion:Store (the co-save) and ReapplyFormEdits redoes it after each load; the forms' own values are kept so a
// load of a save without the edit (or a new game) gets them back.
constexpr std::string_view kOpenKeyKey = "OpenKey";
constexpr std::string_view kPackagesRemovedKey = "PackagesRemoved";

std::mutex editLock;
std::unordered_map<std::uint32_t, RE::TESKey*> originalKeys;                       // reference -> its own key
std::unordered_map<std::uint32_t, std::vector<RE::TESPackage*>> originalPackages;  // base -> its own packages

void SetKey(RE::TESObjectREFR& a_ref, RE::TESKey* a_key)
{
    auto* lock = a_ref.GetLock();
    if (!lock) return;
    std::scoped_lock guard(editLock);
    originalKeys.try_emplace(a_ref.GetFormID(), lock->key);
    lock->key = a_key;
}

std::int32_t ClearPackages(RE::TESNPC& a_npc)
{
    auto& packages = a_npc.aiPackList.listPackages;
    std::vector<RE::TESPackage*> had;
    for (auto* package : packages)
        if (package) had.push_back(package);
    {
        std::scoped_lock guard(editLock);
        originalPackages.try_emplace(a_npc.GetFormID(), had);
    }
    packages.clear();
    return static_cast<std::int32_t>(had.size());
}

void RestoreOriginals()
{
    std::scoped_lock guard(editLock);
    for (const auto& [id, key] : originalKeys) {
        auto* ref = RE::TESForm::GetFormByID<RE::TESObjectREFR>(id);
        if (auto* lock = ref ? ref->GetLock() : nullptr) lock->key = key;
    }
    for (const auto& [id, had] : originalPackages) {
        auto* npc = RE::TESForm::GetFormByID<RE::TESNPC>(id);
        if (!npc) continue;
        auto& packages = npc->aiPackList.listPackages;
        packages.clear();
        for (auto it = had.rbegin(); it != had.rend(); ++it) packages.push_front(*it);
    }
    originalKeys.clear();
    originalPackages.clear();
}
}

// kPostLoadGame / kNewGame: the loaded save's edits (Fusion:Store has just been read) over the forms' own values.
// shortcut: a reference that is not in memory after the load (an unloaded temporary door) keeps its plugin key;
// redo it on cell attach if a mod sets keys on non-persistent doors.
void ReapplyFormEdits()
{
    RestoreOriginals();
    auto& data = store::Get();
    for (const auto owner : data.Owners(kStoreMod, false)) {
        if (!owner) continue;
        if (const auto key = data.Get({ kStoreMod, owner }, kOpenKeyKey)) {
            const auto* id = std::get_if<store::FormRef>(&*key);
            auto* ref = RE::TESForm::GetFormByID<RE::TESObjectREFR>(owner);
            if (id && ref) SetKey(*ref, id->id ? RE::TESForm::GetFormByID<RE::TESKey>(id->id) : nullptr);
        }
        if (data.Has({ kStoreMod, owner }, kPackagesRemovedKey))
            if (auto* npc = RE::TESForm::GetFormByID<RE::TESNPC>(owner)) ClearPackages(*npc);
    }
}
namespace {

S ScriptName(const RE::BSScript::Object& a_object)
{
    const auto* type = a_object.GetTypeInfo();
    return type ? S(type->GetName()) : S();
}
}

bool RegisterLaneD(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;

    static std::once_flag hooks;
    std::call_once(hooks, [] {
        UseAmmoHook<RE::Actor>::Install();
        UseAmmoHook<RE::PlayerCharacter>::Install();
        if (!fusionframework::hooks::Install({ ids::HitDataSetTargetedLimb, reinterpret_cast<void*>(&SetTargetedLimb), reinterpret_cast<void**>(&originalSetTargetedLimb) },
                "Fusion:NVSE SetWeaponLimbDamageMult"))
            spdlog::error("Fusion:NVSE: limb damage hook unavailable; SetWeaponLimbDamageMult has no effect");
    });

    // Inventory
    vm.BindNativeMethod(kScript, "IsPlayable", +[](Global, RE::TESForm* a_item) {
        auto* base = BaseOf(a_item);
        return base && base->GetPlayable(nullptr);
    });
    vm.BindNativeMethod(kScript, "GetWeaponType", +[](Global, RE::TESForm* a_item) -> std::int32_t {
        auto* weapon = WeaponOf(a_item);
        if (!weapon) return 0;
        ld::GunTraits gun;
        gun.pistol = HasKeyword(*weapon, { "WeaponTypePistol" });
        gun.automatic = weapon->weaponData.flags.all(RE::WEAPON_FLAGS::kAutomatic);
        gun.energy = HasKeyword(*weapon, { "WeaponTypeLaser", "WeaponTypePlasma", "WeaponTypeGaussRifle", "WeaponTypeGammaGun" });
        gun.heavy = HasKeyword(*weapon, { "WeaponTypeHeavyGun" });
        gun.launcher = HasKeyword(*weapon, { "WeaponTypeMissileLauncher", "WeaponTypeFatman" });
        return ld::FnvWeaponTypeOf(static_cast<std::int32_t>(weapon->weaponData.type.get()), gun);
    });
    vm.BindNativeMethod(kScript, "GetWeaponAmmoUse", +[](Global, RE::TESForm* a_item) {
        auto* weapon = WeaponOf(a_item);
        return weapon ? AmmoUse(weapon->GetFormID()) : 0;
    });
    vm.BindNativeMethod(kScript, "SetWeaponAmmoUse", +[](Global, std::int32_t a_use, RE::TESForm* a_item) {
        auto* weapon = WeaponOf(a_item);
        return weapon && store::Get().Set({ kStoreMod, weapon->GetFormID() }, kAmmoUseKey, std::max(a_use, 0));
    });
    vm.BindNativeMethod(kScript, "SetWeaponLimbDamageMult", +[](Global, float a_mult, RE::TESForm* a_item) {
        auto* weapon = WeaponOf(a_item);
        return weapon && store::Get().Set({ kStoreMod, weapon->GetFormID() }, kLimbMultKey, static_cast<double>(std::max(a_mult, 0.0f)));
    });
    vm.BindNativeMethod(kScript, "GetWeaponAnimShotsPerSec", +[](Global, RE::TESForm* a_item) -> float {
        auto* weapon = WeaponOf(a_item);
        if (!weapon) return 0.0f;
        const auto& data = weapon->weaponData;
        const float speed = data.speed > 0.0f ? data.speed : 1.0f;
        // shortcut: fire rate from the base form's fire seconds (else its attack delay), OMODs not applied;
        // read the equipped instance if a mod needs modded rates.
        if (data.rangedData && data.rangedData->fireSeconds > 0.0f) return speed / data.rangedData->fireSeconds;
        return data.attackDelaySec > 0.0f ? speed / data.attackDelaySec : speed;
    });
    vm.BindNativeMethod(kScript, "SetCurrentHealth", +[](Global, RE::TESObjectREFR* a_ref, float a_health) {
        if (!a_ref || !a_ref->extraList) return false;
        auto* armor = a_ref->GetObjectReference() ? a_ref->GetObjectReference()->As<RE::TESObjectARMO>() : nullptr;
        a_ref->extraList->SetHealthPerc(ld::HealthFraction(a_health, armor ? static_cast<float>(armor->armorData.health) : 0.0f));
        return true;
    });
    vm.BindNativeMethod(kScript, "SetEquippedCurrentHealth", +[](Global, RE::Actor* a_actor, float a_health, std::int32_t a_slot) {
        auto* list = a_actor ? a_actor->inventoryList : nullptr;
        if (!list) return false;
        const auto mask = ld::BipedMaskForFnvSlot(a_slot);
        bool set = false;
        RE::BSAutoWriteLock lock(list->rwLock);
        for (auto& item : list->data) {
            auto* armor = item.object ? item.object->As<RE::TESObjectARMO>() : nullptr;
            const bool matches = a_slot == 5 ? item.object && item.object->Is(RE::ENUM_FORM_ID::kWEAP)
                                             : armor && (armor->bipedModelData.bipedObjectSlots & mask);
            if (!matches) continue;
            for (auto* stack = item.stackData.get(); stack; stack = stack->nextStack.get())
                if (stack->IsEquipped() && stack->extra) {
                    stack->extra->SetHealthPerc(ld::HealthFraction(a_health, armor ? static_cast<float>(armor->armorData.health) : 0.0f));
                    set = true;
                }
        }
        return set;
    });

    // References
    vm.BindNativeMethod(kScript, "SetOpenKey", +[](Global, RE::TESObjectREFR* a_ref, RE::TESKey* a_key) {
        if (!a_ref || !a_ref->GetLock()) return false;
        SetKey(*a_ref, a_key);
        return store::Get().Set({ kStoreMod, a_ref->GetFormID() }, kOpenKeyKey, store::FormRef{ a_key ? a_key->GetFormID() : 0 });
    });
    vm.BindNativeMethod(kScript, "SetRefCount", +[](Global, RE::TESObjectREFR* a_ref, std::int32_t a_count) {
        if (!a_ref || !a_ref->extraList || a_count < 1) return false;
        a_ref->extraList->SetCount(static_cast<std::int16_t>(std::min(a_count, 0x7FFF)));
        return true;
    });
    vm.BindNativeMethod(kScript, "SetFlagsLow", +[](Global, std::int32_t a_flags, RE::TESForm* a_form) {
        if (!a_form) return false;
        a_form->formFlags = (a_form->formFlags & 0xFFFF0000u) | (static_cast<std::uint32_t>(a_flags) & 0xFFFFu);
        return true;
    });
    vm.BindNativeMethod(kScript, "GetCrosshairRef", +[](Global) -> RE::TESObjectREFR* {
        static REL::Relocation<void**> caster{ ids::ViewCasterSingleton };
        static REL::Relocation<RE::ObjectRefHandle* (*)(void*, RE::ObjectRefHandle*)> pick{ ids::QActivatePickRef };
        if (!*caster) return nullptr;
        RE::ObjectRefHandle handle;
        return pick(*caster, &handle)->get().get();
    });

    // AI packages
    vm.BindNativeMethod(kScript, "RemoveAllPackages", +[](Global, RE::TESForm* a_form) -> std::int32_t {
        auto* npc = BaseOf(a_form) ? BaseOf(a_form)->As<RE::TESNPC>() : nullptr;
        if (!npc) return 0;
        const auto count = ClearPackages(*npc);
        store::Get().Set({ kStoreMod, npc->GetFormID() }, kPackagesRemovedKey, 1);
        return count;
    });

    // Scripts
    vm.BindNativeMethod(kScript, "IsScripted", +[](Global, RE::TESForm* a_form) { return !Attached(a_form).empty(); });
    vm.BindNativeMethod(kScript, "GetScript", +[](Global, RE::TESForm* a_form) {
        const auto scripts = Attached(a_form);
        return scripts.empty() ? S() : ScriptName(*scripts.front());
    });
    vm.BindNativeMethod(kScript, "RemoveScript", +[](Global, RE::TESForm* a_form) {
        auto* vmImpl = VM();
        const auto scripts = Attached(a_form);
        if (!vmImpl || scripts.empty()) return S();
        auto name = ScriptName(*scripts.front());
        for (const auto& object : scripts) vmImpl->GetObjectBindPolicy().UnbindObject(object);
        return name;
    });
    vm.BindNativeMethod(kScript, "SetScript", +[](Global, S a_script, RE::TESForm* a_form) {
        auto* vmImpl = VM();
        if (!vmImpl || !a_form || a_script.empty()) return false;
        for (const auto& object : Attached(a_form)) vmImpl->GetObjectBindPolicy().UnbindObject(object);
        RE::BSTSmartPointer<RE::BSScript::Object> object;
        if (!vmImpl->CreateObject(RE::BSFixedString(a_script), object) || !object) return false;
        vmImpl->GetObjectBindPolicy().BindObject(object, HandleOf(*vmImpl, *a_form));
        return true;
    });
    return true;
}
}
