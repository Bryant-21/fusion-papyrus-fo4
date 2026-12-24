#include "pch.h"

#include "GameIDs.h"
#include "JIP.h"
#include "JIPActor2.h"
#include "JIPActor2Pure.h"
#include "Store.h"

#include <MinHook.h>
#include <xinput.h>

#include <mutex>

// JIP LN gamepad, actor-physics, detection and combat commands.
namespace fusionpapyrus::jip {
// ---------------------------------------------------------------------------------------------------------
// Gamepad: the first connected XInput pad, read straight from XInput (the game's own device is not consulted).
// ---------------------------------------------------------------------------------------------------------

bool ReadPad(XINPUT_STATE& a_state)
{
    using GetStateFn = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
    static const GetStateFn getState = [] {
        for (const auto* dll : { L"XInput1_4.dll", L"XInput1_3.dll", L"XInput9_1_0.dll" }) {
            if (const auto module = ::LoadLibraryW(dll)) return reinterpret_cast<GetStateFn>(::GetProcAddress(module, "XInputGetState"));
        }
        return GetStateFn{};
    }();
    if (!getState) return false;
    for (DWORD user = 0; user < XUSER_MAX_COUNT; ++user) {
        if (getState(user, &a_state) == ERROR_SUCCESS) return true;
    }
    return false;
}

namespace {
using Global = std::monostate;
using namespace actor2;

// ---------------------------------------------------------------------------------------------------------
// Actor helpers
// ---------------------------------------------------------------------------------------------------------

RE::bhkCharacterController* CharController(RE::Actor* a_actor)
{
    auto* process = a_actor ? a_actor->currentProcess : nullptr;
    auto* middle = process ? process->middleHigh : nullptr;
    return middle ? middle->charController.get() : nullptr;
}

constexpr float kRadToDeg = 180.0f / 3.14159265358979f;

// ForEachLoadedActor of FO76.cpp: the player plus every high-process actor.
template <class F>
void ForEachLoadedActor(F&& a_visit)
{
    if (auto* player = RE::PlayerCharacter::GetSingleton()) a_visit(player);
    if (auto* lists = RE::ProcessLists::GetSingleton()) {
        for (const auto& handle : lists->highActorHandles) {
            if (const auto actor = handle.get()) a_visit(actor.get());
        }
    }
}

// ---------------------------------------------------------------------------------------------------------
// SetCombatDisabled: Actor::StartCombat answers false for a blocked (actor, target) pair. Installed on first use.
// ---------------------------------------------------------------------------------------------------------

using StartCombatFn = char (*)(RE::Actor*, RE::Actor*, std::intptr_t);
StartCombatFn g_startCombat = nullptr;
std::mutex g_combatLock;
CombatBlocks g_combatBlocks;
std::once_flag g_combatHookOnce;

char StartCombatHook(RE::Actor* a_actor, RE::Actor* a_target, std::intptr_t a_flags)
{
    if (a_actor) {
        std::scoped_lock lock{ g_combatLock };
        if (g_combatBlocks.Blocked(a_actor->GetFormID(), a_target ? a_target->GetFormID() : 0)) return 0;
    }
    return g_startCombat(a_actor, a_target, a_flags);
}

bool InstallCombatHook()
{
    std::call_once(g_combatHookOnce, [] {
        const auto initialized = MH_Initialize();
        if (initialized != MH_OK && initialized != MH_ERROR_ALREADY_INITIALIZED) {
            spdlog::error("Fusion:JIP: MinHook initialize failed ({}); SetCombatDisabled does nothing", MH_StatusToString(initialized));
            return;
        }
        auto* target = reinterpret_cast<void*>(REL::Relocation<std::uintptr_t>{ ids::ActorStartCombat }.address());
        auto status = MH_CreateHook(target, reinterpret_cast<void*>(&StartCombatHook), reinterpret_cast<void**>(&g_startCombat));
        if (status == MH_OK) status = MH_EnableHook(target);
        if (status != MH_OK) {
            g_startCombat = nullptr;
            spdlog::error("Fusion:JIP: Actor::StartCombat hook failed ({}); SetCombatDisabled does nothing", MH_StatusToString(status));
        }
    });
    return g_startCombat != nullptr;
}

// SetVATSTargetable: VATSMenuPrivate::IsValidVATSTarget answers false for a blocked actor. Installed on first use.
using VatsValidFn = char (*)(const std::uint32_t*, char);
VatsValidFn g_vatsValid = nullptr;
std::mutex g_vatsLock;
VatsBlocks g_vatsBlocks;
std::once_flag g_vatsHookOnce;

char VatsValidHook(const std::uint32_t* a_handle, char a_hostileOnly)
{
    if (a_handle) {
        // The handle is a 32-bit BSPointerHandle; resolve it to a form ID without touching the refcount.
        const auto actor = reinterpret_cast<const RE::ActorHandle*>(a_handle)->get();
        std::scoped_lock lock{ g_vatsLock };
        if (actor && g_vatsBlocks.Blocked(actor->GetFormID())) return 0;
    }
    return g_vatsValid(a_handle, a_hostileOnly);
}

bool InstallVatsHook()
{
    std::call_once(g_vatsHookOnce, [] {
        const auto initialized = MH_Initialize();
        if (initialized != MH_OK && initialized != MH_ERROR_ALREADY_INITIALIZED) {
            spdlog::error("Fusion:JIP: MinHook initialize failed ({}); SetVATSTargetable does nothing", MH_StatusToString(initialized));
            return;
        }
        auto* target = reinterpret_cast<void*>(REL::Relocation<std::uintptr_t>{ ids::VATSIsValidTargetActor }.address());
        auto status = MH_CreateHook(target, reinterpret_cast<void*>(&VatsValidHook), reinterpret_cast<void**>(&g_vatsValid));
        if (status == MH_OK) status = MH_EnableHook(target);
        if (status != MH_OK) {
            g_vatsValid = nullptr;
            spdlog::error("Fusion:JIP: VATS target hook failed ({}); SetVATSTargetable does nothing", MH_StatusToString(status));
        }
    });
    return g_vatsValid != nullptr;
}

// ToggleItemUnique: session-only set of base forms flagged unique (JIP keeps the flag on the form).
std::mutex g_uniqueLock;
std::set<std::uint32_t> g_uniqueItems;
}

void RegisterActor2(RE::BSScript::IVirtualMachine& vm)
{
    // Gamepad (XInput pad 0..3, first connected)
    vm.BindNativeMethod(kScript, "GetLeftStickX", +[](Global) {
        XINPUT_STATE s{};
        return ReadPad(s) ? StickValue(s.Gamepad.sThumbLX) : 0.0f;
    });
    vm.BindNativeMethod(kScript, "GetLeftStickY", +[](Global) {
        XINPUT_STATE s{};
        return ReadPad(s) ? StickValue(s.Gamepad.sThumbLY) : 0.0f;
    });
    vm.BindNativeMethod(kScript, "GetLeftTrigger", +[](Global) {
        XINPUT_STATE s{};
        return ReadPad(s) ? TriggerValue(s.Gamepad.bLeftTrigger) : 0.0f;
    });
    vm.BindNativeMethod(kScript, "GetRightTrigger", +[](Global) {
        XINPUT_STATE s{};
        return ReadPad(s) ? TriggerValue(s.Gamepad.bRightTrigger) : 0.0f;
    });
    vm.BindNativeMethod(kScript, "GetPressedButtons", +[](Global) {
        XINPUT_STATE s{};
        return ReadPad(s) ? static_cast<std::int32_t>(s.Gamepad.wButtons) : 0;
    });

    // Idle, detection, facing
    vm.BindNativeMethod(kScript, "StopIdle", +[](Global, RE::Actor* a_actor) {
        auto* process = a_actor ? a_actor->currentProcess : nullptr;
        if (!process) return;
        REL::Relocation<bool(RE::AIProcess*, RE::Actor&, bool, bool)> stopCurrentIdle{ ids::AIProcessStopCurrentIdle };
        stopCurrentIdle(process, *a_actor, false, false);
    });
    vm.BindNativeMethod(kScript, "ForceActorDetectionValue", +[](Global, RE::Actor* a_actor, std::int32_t a_value, std::int32_t) {
        auto* process = a_actor ? a_actor->currentProcess : nullptr;
        if (!process) return;
        REL::Relocation<void(RE::AIProcess*, float)> setDetectionModifier{ ids::AIProcessSetDetectionModifier };
        setDetectionModifier(process, static_cast<float>(a_value));
    });
    vm.BindNativeMethod(kScript, "GetDetectingActors", +[](Global, RE::Actor* a_actor) -> std::int32_t {
        if (!a_actor) return 0;
        REL::Relocation<RE::DetectionLevels*(RE::Actor*, RE::DetectionLevels&, RE::Actor*, RE::DETECTION_PRIORITY)> requestLevels{ ids::ActorRequestDetectionLevels };
        std::vector<std::uint32_t> found;
        ForEachLoadedActor([&](RE::Actor* other) {
            if (other == a_actor || !other->currentProcess) return;
            RE::DetectionLevels levels{};
            requestLevels(other, levels, a_actor, RE::DETECTION_PRIORITY::kNormal);
            if (levels.visualLevel > 0 || levels.soundLevel > 0) found.push_back(other->GetFormID());
        });
        return found.empty() ? 0 : MakeFormsArray(found);
    });
    // shortcut: JIP's type / flag arguments are accepted and ignored; only the FormList filter narrows the result.
    vm.BindNativeMethod(kScript, "GetAllItems", +[](Global, RE::TESObjectREFR* a_ref, std::int32_t, std::int32_t, std::int32_t, std::int32_t, RE::BGSListForm* a_filter) -> std::int32_t {
        auto* list = a_ref ? a_ref->inventoryList : nullptr;
        if (!list) return 0;
        std::vector<std::uint32_t> found;
        {
            RE::BSAutoReadLock lock(list->rwLock);
            for (const auto& item : list->data)
                if (item.object && item.GetCount() > 0 && (!a_filter || a_filter->ContainsItem(item.object))) found.push_back(item.object->GetFormID());
        }
        return found.empty() ? 0 : MakeFormsArray(found);
    });
    // FNV limbs in actor-value order (the order SetOnCrippledLimbEventHandler reports): head, torso, arms, legs, brain.
    vm.BindNativeMethod(kScript, "CrippleLimb", +[](Global, RE::Actor* a_actor, std::int32_t a_limb, RE::TESObjectREFR*) {
        auto* values = RE::ActorValue::GetSingleton();
        if (!a_actor || !values) return;
        const std::array<RE::ActorValueInfo*, 7> limbs{ values->perceptionCondition, values->enduranceCondition, values->leftAttackCondition,
            values->rightAttackCondition, values->leftMobiltyCondition, values->rightMobilityCondition, values->brainCondition };
        if (a_limb < 0 || a_limb >= static_cast<std::int32_t>(limbs.size()) || !limbs[a_limb]) return;
        a_actor->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kDamage, *limbs[a_limb], -a_actor->GetActorValue(*limbs[a_limb]));
    });
    vm.BindNativeMethod(kScript, "GetHitHealthDamage", +[](Global, RE::Actor* a_actor) {
        auto* process = a_actor ? a_actor->currentProcess : nullptr;
        auto* middle = process ? process->middleHigh : nullptr;
        return middle && middle->lastHitData ? middle->lastHitData->healthDamage : 0.0f;
    });

    // Combat
    vm.BindNativeMethod(kScript, "SetCombatDisabled", +[](Global, RE::Actor* a_actor, std::int32_t a_disabled, RE::Actor* a_target) {
        if (!a_actor || (a_disabled != 0 && !InstallCombatHook())) return;
        std::scoped_lock lock{ g_combatLock };
        g_combatBlocks.Set(a_actor->GetFormID(), a_target ? a_target->GetFormID() : 0, a_disabled != 0);
    });

    vm.BindNativeMethod(kScript, "SetVATSTargetable", +[](Global, RE::Actor* a_actor, std::int32_t a_targetable) {
        if (!a_actor || (a_targetable == 0 && !InstallVatsHook())) return;
        std::scoped_lock lock{ g_vatsLock };
        g_vatsBlocks.Set(a_actor->GetFormID(), a_targetable != 0);
    });

    // Water
    vm.BindNativeMethod(kScript, "IsInWater", +[](Global, RE::Actor* a_actor) { return a_actor && a_actor->IsInWater(); });
    vm.BindNativeMethod(kScript, "GetWaterImmersionPerc", +[](Global, RE::Actor* a_actor) {
        if (!a_actor) return 0.0f;
        const auto bounds = a_actor->GetBoundMax().z - a_actor->GetBoundMin().z;
        return WaterImmersion(a_actor->GetRelevantWaterHeight(), a_actor->GetPositionZ(), bounds);
    });

    // Character controller: velocity (script unit = 0.1 m/s), tilt (degrees), fall time
    vm.BindNativeMethod(kScript, "GetActorVelocity", +[](Global, RE::Actor* a_actor, std::string a_axis) {
        auto* controller = CharController(a_actor);
        if (!controller) return 0.0f;
        RE::hkVector4f v;
        controller->GetLinearVelocityImpl(v);
        const auto axis = AxisIndex(a_axis);
        const float value = axis >= 0 ? v[axis] : std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
        return MetersPerSecondToScript(value);
    });
    vm.BindNativeMethod(kScript, "SetActorVelocity", +[](Global, RE::Actor* a_actor, std::string a_axis, float a_value) {
        auto* controller = CharController(a_actor);
        const auto axis = AxisIndex(a_axis);
        if (!controller || axis < 0) return;
        RE::hkVector4f v;
        controller->GetLinearVelocityImpl(v);
        v[axis] = ScriptToMetersPerSecond(a_value);
        controller->SetLinearVelocityImpl(v);
    });
    vm.BindNativeMethod(kScript, "PushActorNoRagdoll", +[](Global, RE::Actor* a_actor, float a_force, float a_heading, RE::TESObjectREFR*, std::int32_t) {
        auto* controller = CharController(a_actor);
        if (!controller) return;
        float x = 0.0f, y = 0.0f;
        HeadingVector(a_heading, x, y);
        const float impulse = ScriptToMetersPerSecond(a_force);
        RE::hkVector4f v;
        controller->GetLinearVelocityImpl(v);
        v.x += x * impulse;
        v.y += y * impulse;
        controller->SetLinearVelocityImpl(v);
    });
    vm.BindNativeMethod(kScript, "GetActorTiltAngle", +[](Global, RE::Actor* a_actor, std::string a_axis) {
        auto* controller = CharController(a_actor);
        if (!controller) return 0.0f;
        switch (AxisIndex(a_axis)) {
        case 0: return controller->pitchAngle * kRadToDeg;
        case 1: return controller->rollAngle * kRadToDeg;
        case 2: return a_actor->GetHeading() * kRadToDeg;
        default: return 0.0f;
        }
    });
    vm.BindNativeMethod(kScript, "SetActorTiltAngle", +[](Global, RE::Actor* a_actor, std::string a_axis, float a_degrees) {
        auto* controller = CharController(a_actor);
        if (!controller) return;
        const float radians = a_degrees / kRadToDeg;
        if (const auto axis = AxisIndex(a_axis); axis == 0) controller->pitchAngle = radians;
        else if (axis == 1) controller->rollAngle = radians;
    });
    vm.BindNativeMethod(kScript, "ResetFallTime", +[](Global, RE::Actor* a_actor) {
        // +0x328 is what the engine's own console command prints as the actor's "fall timer"; +0x32C is the in-air time.
        if (auto* controller = CharController(a_actor)) controller->fallStartHeight = controller->fallTime = 0.0f;
    });
    vm.BindNativeMethod(kScript, "ReloadCharController", +[](Global, RE::Actor* a_actor) {
        auto* controller = CharController(a_actor);
        if (!controller) return;
        a_actor->UpdateCharacterControllerSimulationSettings(*controller);
        a_actor->SetPosition(a_actor->GetPosition(), true);
    });

    // Player / items
    vm.BindNativeMethod(kScript, "TogglePipBoyLight", +[](Global, std::int32_t a_state) -> std::int32_t {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) return 0;
        if (a_state >= 0 && (a_state != 0) != player->IsPipboyLightOn()) player->ShowPipboyLight(a_state != 0, false);
        return player->IsPipboyLightOn() ? 1 : 0;
    });
    vm.BindNativeMethod(kScript, "ToggleItemUnique", +[](Global, RE::TESForm* a_item, std::int32_t a_unique) {
        auto* ref = a_item ? a_item->As<RE::TESObjectREFR>() : nullptr;
        auto* base = ref ? ref->GetObjectReference() : a_item;
        if (!base) return;
        std::scoped_lock lock{ g_uniqueLock };
        if (a_unique != 0) g_uniqueItems.insert(base->GetFormID());
        else g_uniqueItems.erase(base->GetFormID());
    });
}
}
