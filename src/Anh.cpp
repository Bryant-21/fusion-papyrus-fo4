#include "pch.h"

#include "Anh.h"

#include <algorithm>
#include <cmath>

// AnhNVSE commands with no plain-Papyrus form: armor rating, weapon timing and rumble, encounter zones, camera FOV.
// Behaviour follows AnhNVSE's commands; the code is ours.
namespace fusionpapyrus::anh {
namespace {
using Global = std::monostate;

constexpr std::uint32_t kPlayerRefID = 0x14;
constexpr std::uint32_t kPlayerBaseID = 0x7;

// Item arguments take a base form or a reference (its base).
RE::TESForm* BaseOf(RE::TESForm* a_form)
{
    auto* ref = a_form ? a_form->As<RE::TESObjectREFR>() : nullptr;
    return ref ? ref->GetObjectReference() : a_form;
}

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

RE::TESObjectWEAP* WeaponOf(RE::TESForm* a_form)
{
    if (!a_form) return nullptr;
    if (auto* actor = a_form->As<RE::Actor>()) return EquippedWeapon(*actor);
    auto* base = BaseOf(a_form);
    return base ? base->As<RE::TESObjectWEAP>() : nullptr;
}

RE::TESObjectARMO* ArmorOf(RE::TESForm* a_form)
{
    auto* base = BaseOf(a_form);
    return base ? base->As<RE::TESObjectARMO>() : nullptr;
}

RE::BGSEncounterZone* ZoneOf(RE::TESForm* a_form)
{
    return a_form ? a_form->As<RE::BGSEncounterZone>() : nullptr;
}

RE::TESObjectWEAP::RangedData* RangedOf(RE::TESForm* a_form)
{
    auto* weapon = WeaponOf(a_form);
    return weapon ? weapon->weaponData.rangedData : nullptr;
}
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;

    vm.BindNativeMethod(kScript, "GetArmorARAlt", +[](Global, RE::TESForm* a_item) -> std::int32_t {
        const auto* armor = ArmorOf(a_item);
        return armor ? armor->armorData.rating : 0;
    });
    vm.BindNativeMethod(kScript, "SetArmorARAlt", +[](Global, std::int32_t a_rating, RE::TESForm* a_item) {
        if (auto* armor = ArmorOf(a_item)) armor->armorData.rating = static_cast<std::uint16_t>(std::clamp(a_rating, 0, 0xFFFF));
    });

    // Same reading as Fusion:NVSE.GetWeaponAnimShotsPerSec: shots per second = speed / fire seconds (else attack delay).
    vm.BindNativeMethod(kScript, "SetWeaponAnimShotsPerSec", +[](Global, float a_shots, RE::TESForm* a_item) {
        auto* weapon = WeaponOf(a_item);
        if (!weapon || !(a_shots > 0.0f)) return;
        auto& data = weapon->weaponData;
        const float speed = data.speed > 0.0f ? data.speed : 1.0f;
        if (data.rangedData && data.rangedData->fireSeconds > 0.0f) data.rangedData->fireSeconds = speed / a_shots;
        else data.attackDelaySec = speed / a_shots;
    });
    vm.BindNativeMethod(kScript, "SetWeaponAnimReloadTime", +[](Global, float a_seconds, RE::TESForm* a_item) {
        if (auto* ranged = RangedOf(a_item)) ranged->reloadSeconds = a_seconds;
    });
    vm.BindNativeMethod(kScript, "SetWeaponRumbleDuration", +[](Global, float a_seconds, RE::TESForm* a_item) {
        if (auto* ranged = RangedOf(a_item)) ranged->firingRumbleDuration = a_seconds;
    });
    vm.BindNativeMethod(kScript, "SetWeaponRumbleRightMotor", +[](Global, float a_strength, RE::TESForm* a_item) {
        if (auto* ranged = RangedOf(a_item)) ranged->firingRumbleRightMotorStrength = a_strength;
    });
    vm.BindNativeMethod(kScript, "SetWeaponRumbleLeftMotor", +[](Global, float a_strength, RE::TESForm* a_item) {
        if (auto* ranged = RangedOf(a_item)) ranged->firingRumbleLeftMotorStrength = a_strength;
    });
    // FNV wavelength is seconds; Fallout 4's rumble period is milliseconds (as the porting tool maps the record field).
    vm.BindNativeMethod(kScript, "SetWeaponRumbleWavelength", +[](Global, float a_seconds, RE::TESForm* a_item) {
        auto* ranged = RangedOf(a_item);
        if (ranged && std::isfinite(a_seconds) && a_seconds >= 0.0f)
            ranged->rumblePeriod = static_cast<std::uint32_t>(std::lround(std::min(a_seconds * 1000.0f, 4.0e9f)));
    });

    vm.BindNativeMethod(kScript, "GetZoneMinLevel", +[](Global, RE::TESForm* a_zone) -> std::int32_t {
        const auto* zone = ZoneOf(a_zone);
        return zone ? zone->data.minLevel : -1;
    });
    vm.BindNativeMethod(kScript, "GetZoneMatchLevel", +[](Global, RE::TESForm* a_zone) -> std::int32_t {
        const auto* zone = ZoneOf(a_zone);
        return zone ? (zone->data.flags.all(RE::ENCOUNTER_ZONE_DATA::FLAG::kMatchPCBelowMin) ? 1 : 0) : -1;
    });
    vm.BindNativeMethod(kScript, "GetZoneOwner", +[](Global, RE::TESForm* a_zone) -> RE::TESForm* {
        const auto* zone = ZoneOf(a_zone);
        return zone ? zone->data.zoneOwner : nullptr;
    });
    vm.BindNativeMethod(kScript, "GetZoneLevel", +[](Global, RE::TESForm* a_zone) -> std::int32_t {
        const auto* zone = ZoneOf(a_zone);
        return zone ? zone->gameData.zoneLevel : 0;
    });
    vm.BindNativeMethod(kScript, "SetZoneMinLevel", +[](Global, RE::TESForm* a_zone, std::int32_t a_level) {
        if (auto* zone = ZoneOf(a_zone)) zone->data.minLevel = static_cast<std::int8_t>(std::clamp(a_level, 0, 127));
    });
    vm.BindNativeMethod(kScript, "SetZoneOwner", +[](Global, RE::TESForm* a_zone, RE::TESForm* a_owner) {
        auto* zone = ZoneOf(a_zone);
        if (!zone) return;
        const bool player = !a_owner || a_owner->GetFormID() == kPlayerRefID;
        zone->data.zoneOwner = player ? RE::TESForm::GetFormByID(kPlayerBaseID) : BaseOf(a_owner);
    });

    vm.BindNativeMethod(kScript, "GetCameraFOV", +[](Global, std::int32_t a_firstPerson) -> float {
        const auto* camera = RE::PlayerCamera::GetSingleton();
        if (!camera) return 0.0f;
        return a_firstPerson ? camera->firstPersonFOV : camera->worldFOV;
    });

    spdlog::info("Fusion:Anh natives bound");
    return true;
}
}
