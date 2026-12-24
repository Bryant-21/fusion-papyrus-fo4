#include "pch.h"

#include "JIPEvents.h"

#include "JIP.h"
#include "NVSEEventsPure.h"
#include "NVSEEvents.h"

// JIP LN's SetOn*EventHandler / SetGameMainLoopCallback and GetHitAttacker / GetHitWeapon over the shared
// handler registry of src/NVSEEvents.cpp.
namespace fusionpapyrus::jip::events {
namespace {
using Global = std::monostate;
using S = std::string;
namespace ev = fusionpapyrus::nvse::events;

std::uint32_t IDOf(const RE::TESForm* a_form) { return a_form ? a_form->GetFormID() : 0; }

std::int32_t Set(std::string_view a_event, const S& a_udf, std::int32_t a_addRemove, const std::array<std::uint32_t, 3>& a_filters = {})
{
    return ev::SetHandler(a_event, a_udf, a_addRemove != 0, a_filters) ? 1 : 0;
}
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;

    vm.BindNativeMethod(kScript, "SetOnCriticalHitEventHandler",
        +[](Global, S a_udf, std::int32_t a_add, RE::TESForm* a_target, RE::TESForm* a_attacker, RE::TESForm* a_weapon) {
            return Set(ev::kCriticalHit, a_udf, a_add, { IDOf(a_target), IDOf(a_attacker), IDOf(a_weapon) });
        });
    vm.BindNativeMethod(kScript, "SetOnDialogTopicEventHandler", +[](Global, S a_udf, std::int32_t a_add, RE::TESForm* a_topic) {
        return Set(ev::kDialogTopic, a_udf, a_add, { IDOf(a_topic), 0, 0 });
    });
    vm.BindNativeMethod(kScript, "SetOnQuestStageEventHandler", +[](Global, S a_udf, std::int32_t a_add, RE::TESForm* a_quest, std::int32_t a_stage) {
        return Set(ev::kQuestStage, a_udf, a_add, { IDOf(a_quest), static_cast<std::uint32_t>(std::max(a_stage, 0)), 0 });
    });
    vm.BindNativeMethod(kScript, "SetOnFastTravelEventHandler", +[](Global, S a_udf, std::int32_t a_add) { return Set(ev::kFastTravel, a_udf, a_add); });
    vm.BindNativeMethod(kScript, "SetOnLocationDiscoverEventHandler", +[](Global, S a_udf, std::int32_t a_add) { return Set(ev::kLocationDiscover, a_udf, a_add); });
    vm.BindNativeMethod(kScript, "SetOnNoteAddedEventHandler", +[](Global, S a_udf, std::int32_t a_add) { return Set(ev::kNoteAdded, a_udf, a_add); });
    vm.BindNativeMethod(kScript, "SetOnProjectileImpactEventHandler", +[](Global, S a_udf, std::int32_t a_add, RE::TESForm* a_projectile) {
        return Set(ev::kProjectileImpact, a_udf, a_add, { IDOf(a_projectile), 0, 0 });
    });
    vm.BindNativeMethod(kScript, "SetGameMainLoopCallback", +[](Global, S a_udf, std::int32_t a_add, std::int32_t a_delay, std::int32_t a_mode) -> std::int32_t {
        return ev::SetMainLoopCallback(a_udf, a_add != 0, a_delay, a_mode) ? 1 : 0;
    });
    vm.BindNativeMethod(kScript, "SetOnMenuOpenEventHandler", +[](Global, S a_udf, std::int32_t a_add, std::int32_t a_menu) {
        return Set(ev::kMenuOpen, a_udf, a_add, { static_cast<std::uint32_t>(std::max(a_menu, 0)), 0, 0 });
    });
    vm.BindNativeMethod(kScript, "SetOnMenuCloseEventHandler", +[](Global, S a_udf, std::int32_t a_add, std::int32_t a_menu) {
        return Set(ev::kMenuClose, a_udf, a_add, { static_cast<std::uint32_t>(std::max(a_menu, 0)), 0, 0 });
    });
    // The same registry entry as SetEventHandler "OnControlDown:<control>".
    vm.BindNativeMethod(kScript, "SetOnControlDownEventHandler", +[](Global, S a_udf, std::int32_t a_add, std::int32_t a_control) {
        return Set("oncontroldown:" + std::to_string(a_control), a_udf, a_add);
    });
    // Dispatched by src/NVSEEvents.cpp's input observer with the key's DirectInput code.
    vm.BindNativeMethod(kScript, "SetOnKeyDownEventHandler", +[](Global, S a_udf, std::int32_t a_add, std::int32_t a_key) {
        return Set(std::string(ev::kKeyDownPrefix) + std::to_string(a_key), a_udf, a_add);
    });
    vm.BindNativeMethod(kScript, "SetOnCrippledLimbEventHandler", +[](Global, S a_udf, std::int32_t a_add, RE::TESForm* a_actor) {
        return Set(ev::kCrippledLimb, a_udf, a_add, { IDOf(a_actor), 0, 0 });
    });
    vm.BindNativeMethod(kScript, "SetOnPlayGroupEventHandler", +[](Global, S a_udf, std::int32_t a_add, RE::TESForm* a_actor, S a_group) -> std::int32_t {
        const auto tag = ev::pure::FnvGroupTag(a_group);
        if (!tag) {
            spdlog::warn("Fusion:JIP SetOnPlayGroupEventHandler: no Fallout 4 animation event for group {}", a_group);
            return 0;
        }
        return Set(std::string(ev::kPlayGroupPrefix) + ev::pure::Lower(*tag), a_udf, a_add, { IDOf(a_actor), 0, 0 });
    });
    vm.BindNativeMethod(kScript, "SetOnAnimActionEventHandler", +[](Global, S a_udf, std::int32_t a_add, RE::TESForm* a_actor, std::int32_t a_action) -> std::int32_t {
        const auto tags = ev::pure::FnvAnimActionTags(a_action);
        if (tags.empty()) {
            spdlog::warn("Fusion:JIP SetOnAnimActionEventHandler: no Fallout 4 animation event for FNV anim action {}", a_action);
            return 0;
        }
        std::int32_t changed = 0;
        for (const auto tag : tags)
            changed |= Set(std::string(ev::kAnimActionPrefix) + ev::pure::Lower(tag), a_udf, a_add, { IDOf(a_actor), static_cast<std::uint32_t>(a_action), 0 });
        return changed;
    });
    vm.BindNativeMethod(kScript, "GetHitAttacker", +[](Global, RE::TESObjectREFR* a_ref) { return ev::LastHitAttacker(a_ref); });
    vm.BindNativeMethod(kScript, "GetHitWeapon", +[](Global, RE::TESObjectREFR* a_ref) { return ev::LastHitWeapon(a_ref); });

    return true;
}
}
