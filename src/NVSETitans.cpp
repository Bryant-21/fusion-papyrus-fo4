#include "pch.h"

#include "NVSE.h"
#include "NVSEShowOffPure.h"
#include "Store.h"
#include "Titans.h"

// xNVSE armor / weapon commands New Vegas mods call. Behaviour follows xNVSE's commands; the
// code is ours. FNV record values Fallout 4 has no field for come from the FNVFormData catalog (TitansPure.h).
namespace fusionpapyrus::titans {
namespace {
using Global = std::monostate;
using S = std::string;

constexpr RE::TESFormID kPhysicalDamage = 0x060A87;  // Fallout4.esm dtPhysical

template <class T>
T* ItemOf(RE::TESForm* a_form)
{
    auto* base = BaseOf(a_form);
    return base ? base->As<T>() : nullptr;
}

// FNV item arguments name the weapon itself, a reference of it or an actor (its equipped weapon).
RE::TESObjectWEAP* WeaponOf(RE::TESForm* a_form)
{
    if (auto* actor = a_form ? a_form->As<RE::Actor>() : nullptr) {
        if (const auto& biped = actor->GetBiped(false))
            for (const auto& object : biped->object)
                if (auto* weapon = object.parent.object ? object.parent.object->As<RE::TESObjectWEAP>() : nullptr) return weapon;
        return nullptr;
    }
    return ItemOf<RE::TESObjectWEAP>(a_form);
}

S GetBipedModelPath(Global, std::int32_t a_which, RE::TESForm* a_item)
{
    auto* armor = ItemOf<RE::TESObjectARMO>(a_item);
    if (!armor || a_which < 0 || a_which > 3) return {};
    if (a_which >= 2) return pure::FnvModelPath(armor->worldModel[a_which - 2].GetModel());
    auto* addon = PrimaryAddonOf(*armor);
    return addon ? pure::FnvModelPath(addon->bipedModel[a_which].GetModel()) : S();
}

// The object effect (enchantment) of an armor or weapon (a reference: its base).
RE::TESForm* GetObjectEffect(Global, RE::TESForm* a_item)
{
    auto* item = BaseOf(a_item);
    auto* enchantable = item ? RE::fallout_cast<RE::TESEnchantableForm*>(item) : nullptr;
    return enchantable ? enchantable->formEnchanting : nullptr;
}

// FNV DT is Fallout 4 physical damage resistance, point for point (pure::DTToPhysicalResistance, the porting tool's rule).
float GetArmorDT(Global, RE::TESForm* a_item)
{
    auto* armor = ItemOf<RE::TESObjectARMO>(a_item);
    const auto* types = armor ? armor->armorData.damageTypes : nullptr;
    if (!types) return 0.0f;
    for (const auto& entry : *types)
        if (entry.first && entry.first->GetFormID() == kPhysicalDamage) return static_cast<float>(entry.second.i);
    return 0.0f;
}

void SetArmorDT(Global, float a_dt, RE::TESForm* a_item)
{
    auto* armor = ItemOf<RE::TESObjectARMO>(a_item);
    auto* physical = RE::TESForm::GetFormByID(kPhysicalDamage);
    if (!armor || !physical) return;
    auto*& types = armor->armorData.damageTypes;
    if (!types) types = new (RE::malloc(sizeof(*types))) std::remove_pointer_t<std::remove_reference_t<decltype(types)>>();
    RE::BGSTypedFormValuePair::SharedVal value{};
    value.i = pure::DTToPhysicalResistance(a_dt);
    for (auto& entry : *types)
        if (entry.first == physical) {
            entry.second = value;
            return;
        }
    types->push_back({ physical, value });
}

// FNV armor / weapon values Fallout 4 records have no field for: what a Set* command stored (Fusion:Store mod
// "FNVFormData", owner = the base form, saved in the co-save), else the catalog value.
constexpr std::string_view kStoreMod = "FNVFormData";
using CatalogInt = std::optional<int> pure::FormData::*;

std::optional<std::int32_t> Kept(const RE::TESForm* a_item, std::string_view a_key, CatalogInt a_catalog)
{
    if (!a_item) return std::nullopt;
    if (const auto value = store::Get().Get({ kStoreMod, a_item->GetFormID() }, a_key))
        if (const auto* number = std::get_if<std::int32_t>(&*value)) return *number;
    const auto* data = CatalogData(a_item);
    return data ? data->*a_catalog : std::nullopt;
}

void Keep(const RE::TESForm* a_item, std::string_view a_key, std::int32_t a_value)
{
    if (a_item) store::Get().Set({ kStoreMod, a_item->GetFormID() }, a_key, a_value);
}

// xNVSE GetEquipType: the ETYP code of an armor or weapon (0 big guns .. 3 melee, 4 unarmed, 5 thrown, 6 mine,
// 7 body wear, 8 head wear, 9 hand wear, 10 chems .. 13 alcohol); -1 (none) for a form without one.
std::int32_t GetEquipType(Global, RE::TESForm* a_item) { return Kept(BaseOf(a_item), "EquipType", &pure::FormData::equipType).value_or(-1); }

// xNVSE GetEquipmentSlotsMask (GetESM): the FNV biped slot bitmask (bit 2 upper body, 17-19 body add-ons, ...) of an
// armor or armor addon; Fallout 4's own slots are another numbering, so this is only the porting tool's value or a Set.
std::int32_t GetEquipmentSlotsMask(Global, RE::TESForm* a_item) { return Kept(BaseOf(a_item), "SlotsMask", &pure::FormData::slotsMask).value_or(0); }
void SetEquipmentSlotsMask(Global, std::int32_t a_mask, RE::TESForm* a_item) { Keep(BaseOf(a_item), "SlotsMask", a_mask); }

// xNVSE GetEquipmentBipedMask (GetEBM): the BMDT general flags (4 has backpack, 8 medium, 32 power armor, 64 non-playable, 128 heavy).
std::int32_t GetEquipmentBipedMask(Global, RE::TESForm* a_item) { return Kept(BaseOf(a_item), "BipedMask", &pure::FormData::bipedMask).value_or(0); }
void SetEquipmentBipedMask(Global, std::int32_t a_mask, RE::TESForm* a_item) { Keep(BaseOf(a_item), "BipedMask", a_mask); }

// xNVSE GetArmorAR (GetArmorArmorRating): the FNV DNAM armor rating in hundredths (scripts multiply by 0.01). Fallout 4 armor has
// no rating (DT is the damage resistance, GetArmorDT), so it is the porting tool's value or a Set.
std::int32_t GetArmorAR(Global, RE::TESForm* a_item) { return Kept(BaseOf(a_item), "ArmorRating", &pure::FormData::armorRating).value_or(0); }
void SetArmorAR(Global, std::int32_t a_rating, RE::TESForm* a_item) { Keep(BaseOf(a_item), "ArmorRating", a_rating); }

std::int32_t WeaponFlagsOf(const RE::TESObjectWEAP& a_weapon, int a_word)
{
    const auto kept = a_word == 1 ? Kept(&a_weapon, "WeaponFlags1", &pure::FormData::weaponFlags1) : Kept(&a_weapon, "WeaponFlags2", &pure::FormData::weaponFlags2);
    return nvse::showoff::pure::FnvWeaponFlags(a_word, kept.value_or(0), a_weapon.weaponData.flags.underlying());
}

void SetWeaponFlagsOf(RE::TESObjectWEAP& a_weapon, int a_word, std::int32_t a_mask)
{
    Keep(&a_weapon, a_word == 1 ? "WeaponFlags1" : "WeaponFlags2", a_mask);
    const std::uint32_t before = a_weapon.weaponData.flags.underlying();
    const auto after = nvse::showoff::pure::ApplyFnvWeaponFlags(a_word, static_cast<std::uint32_t>(a_mask), before);
    if (const auto added = after & ~before) a_weapon.weaponData.flags.set(static_cast<RE::WEAPON_FLAGS>(added));
    if (const auto removed = before & ~after) a_weapon.weaponData.flags.reset(static_cast<RE::WEAPON_FLAGS>(removed));
}

std::int32_t GetWeaponFlags(Global, std::int32_t a_word, RE::TESForm* a_item)
{
    const auto* weapon = WeaponOf(a_item);
    return weapon ? WeaponFlagsOf(*weapon, a_word) : 0;
}

void SetWeaponFlags(Global, std::int32_t a_word, std::int32_t a_mask, RE::TESForm* a_item)
{
    if (auto* weapon = WeaponOf(a_item)) SetWeaponFlagsOf(*weapon, a_word, a_mask);
}

// Index 0-7 is a Flags1 bit, 8+ a Flags2 bit (ShowOff's numbering, as WeaponHasFlag).
void SetWeaponFlag(Global, std::int32_t a_flag, std::int32_t a_value, RE::TESForm* a_item)
{
    auto* weapon = WeaponOf(a_item);
    if (!weapon || a_flag < 0 || a_flag >= 40) return;
    const int word = a_flag < 8 ? 1 : 2, bit = a_flag < 8 ? a_flag : a_flag - 8;
    const auto mask = static_cast<std::uint32_t>(WeaponFlagsOf(*weapon, word));
    SetWeaponFlagsOf(*weapon, word, static_cast<std::int32_t>(a_value ? mask | (1u << bit) : mask & ~(1u << bit)));
}

std::int32_t GetWeaponReloadAnim(Global, RE::TESForm* a_item)
{
    const auto* data = CatalogData(WeaponOf(a_item));
    return data && data->reloadAnim ? *data->reloadAnim : 0;
}

std::int32_t GetWeaponAttackAnimation(Global, RE::TESForm* a_item)
{
    const auto* data = CatalogData(WeaponOf(a_item));
    return data && data->attackAnim ? pure::FnvAttackAnimIndex(*data->attackAnim) : 0;
}

// FNV sight FOV (degrees) = the zoom's FOV multiplier x fDefaultWorldFOV. Fallout 4 zoom data forms are shared by
// many weapons, so a set gives the weapon its own copy first (BGSZoomData: TESForm 0x20, fFOVMult +0x20; 0x48
// bytes). Session only, as xNVSE; instances made earlier keep their zoom.
constexpr std::size_t kZoomDataSize = 0x48, kZoomFovMult = 0x20;
std::mutex zoomLock;
std::unordered_map<RE::TESFormID, std::byte*> ownZoom;

float DefaultWorldFov()
{
    const auto* setting = RE::GetINISetting("fDefaultWorldFOV:Display");
    return setting ? setting->GetFloat() : 70.0f;
}

float GetWeaponSightFOV(Global, RE::TESForm* a_item)
{
    auto* weapon = WeaponOf(a_item);
    if (!weapon) return 0.0f;
    {
        std::scoped_lock guard(zoomLock);
        if (!ownZoom.contains(weapon->GetFormID()))
            if (const auto* data = CatalogData(weapon); data && data->sightFov) return *data->sightFov;
    }
    const auto* zoom = reinterpret_cast<const std::byte*>(weapon->weaponData.zoomData);
    return zoom ? pure::MultToSightFov(*reinterpret_cast<const float*>(zoom + kZoomFovMult), DefaultWorldFov()) : 0.0f;
}

void SetWeaponSightFOV(Global, float a_fov, RE::TESForm* a_item)
{
    auto* weapon = WeaponOf(a_item);
    auto* zoom = weapon ? reinterpret_cast<std::byte*>(weapon->weaponData.zoomData) : nullptr;
    if (!zoom || a_fov <= 0.0f) return;
    std::scoped_lock guard(zoomLock);
    auto& own = ownZoom[weapon->GetFormID()];
    if (!own) {
        own = static_cast<std::byte*>(RE::malloc(kZoomDataSize));
        std::memcpy(own, zoom, kZoomDataSize);
        weapon->weaponData.zoomData = reinterpret_cast<RE::BGSZoomData*>(own);
    }
    *reinterpret_cast<float*>(own + kZoomFovMult) = pure::SightFovToMult(a_fov, DefaultWorldFov());
}

std::mutex scopeLock;
std::unordered_map<RE::TESFormID, S> scopeModels;

S GetScopeModelPath(Global, RE::TESForm* a_item)
{
    auto* weapon = WeaponOf(a_item);
    return weapon ? ScopeModel(*weapon) : S();
}

void SetScopeModelPath(Global, S a_path, RE::TESForm* a_item)
{
    if (auto* weapon = WeaponOf(a_item)) SetScopeModel(*weapon, std::move(a_path));
}

// The converted UDF script for a script file (pure::UdfScriptName), "" when the VM has no such script.
S CompileScript(Global, S a_path)
{
    const auto name = pure::UdfScriptName(a_path);
    const auto* game = RE::GameVM::GetSingleton();
    const auto vm = game ? game->GetVM() : nullptr;
    RE::BSTSmartPointer<RE::BSScript::ObjectTypeInfo> type;
    return !name.empty() && vm && vm->GetScriptObjectType(RE::BSFixedString(name), type) && type ? name : S();
}
}

std::int32_t FnvWeaponFlagsWord(const RE::TESObjectWEAP& a_weapon, int a_word) { return WeaponFlagsOf(a_weapon, a_word); }

// FNV's scope model is a NIF xNVSE / JohnnyGuitar swap on the weapon; Fallout 4 scopes are zoom-data overlays drawn by
// ScopeMenu, so the path is kept for the scripts and HUD code that read it.
std::string ScopeModel(const RE::TESObjectWEAP& a_weapon)
{
    {
        std::scoped_lock guard(scopeLock);
        if (const auto it = scopeModels.find(a_weapon.GetFormID()); it != scopeModels.end()) return it->second;
    }
    const auto* data = CatalogData(&a_weapon);
    return data && data->scopeModel ? *data->scopeModel : std::string();
}

void SetScopeModel(const RE::TESObjectWEAP& a_weapon, std::string a_path)
{
    std::scoped_lock guard(scopeLock);
    scopeModels[a_weapon.GetFormID()] = std::move(a_path);
}

bool RegisterNVSE(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    using nvse::kScript;
    vm.BindNativeMethod(kScript, "GetBipedModelPath", GetBipedModelPath);
    vm.BindNativeMethod(kScript, "GetArmorDT", GetArmorDT);
    vm.BindNativeMethod(kScript, "GetObjectEffect", GetObjectEffect);
    vm.BindNativeMethod(kScript, "SetArmorDT", SetArmorDT);
    vm.BindNativeMethod(kScript, "GetEquipType", GetEquipType);
    vm.BindNativeMethod(kScript, "GetEquipmentSlotsMask", GetEquipmentSlotsMask);
    vm.BindNativeMethod(kScript, "SetEquipmentSlotsMask", SetEquipmentSlotsMask);
    vm.BindNativeMethod(kScript, "GetEquipmentBipedMask", GetEquipmentBipedMask);
    vm.BindNativeMethod(kScript, "SetEquipmentBipedMask", SetEquipmentBipedMask);
    vm.BindNativeMethod(kScript, "GetArmorAR", GetArmorAR);
    vm.BindNativeMethod(kScript, "SetArmorAR", SetArmorAR);
    vm.BindNativeMethod(kScript, "GetWeaponFlags1", +[](Global, RE::TESForm* a_item) { return GetWeaponFlags({}, 1, a_item); });
    vm.BindNativeMethod(kScript, "GetWeaponFlags2", +[](Global, RE::TESForm* a_item) { return GetWeaponFlags({}, 2, a_item); });
    vm.BindNativeMethod(kScript, "SetWeaponFlags1", +[](Global, std::int32_t a_mask, RE::TESForm* a_item) { SetWeaponFlags({}, 1, a_mask, a_item); });
    vm.BindNativeMethod(kScript, "SetWeaponFlags2", +[](Global, std::int32_t a_mask, RE::TESForm* a_item) { SetWeaponFlags({}, 2, a_mask, a_item); });
    vm.BindNativeMethod(kScript, "SetWeaponFlag", SetWeaponFlag);
    vm.BindNativeMethod(kScript, "GetWeaponReloadAnim", GetWeaponReloadAnim);
    vm.BindNativeMethod(kScript, "GetWeaponAttackAnimation", GetWeaponAttackAnimation);
    vm.BindNativeMethod(kScript, "GetWeaponSightFOV", GetWeaponSightFOV);
    vm.BindNativeMethod(kScript, "SetWeaponSightFOV", SetWeaponSightFOV);
    vm.BindNativeMethod(kScript, "GetScopeModelPath", GetScopeModelPath);
    vm.BindNativeMethod(kScript, "SetScopeModelPath", SetScopeModelPath);
    vm.BindNativeMethod(kScript, "CompileScript", CompileScript);
    spdlog::info("Fusion:NVSE armor, weapon and actor natives bound");
    return true;
}
}
