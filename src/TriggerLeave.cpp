#include "pch.h"

#include "TriggerLeave.h"

#include <cmath>

namespace fusionpapyrus::triggerleave {
namespace {
// An actor touches a trigger with its body, not with its middle. A walking person is reported at 40 units from the edge;
// the rest is for the way it covers between the report and the question.
constexpr float kHalfWidth = 56.0f;
constexpr float kHalfHeight = 64.0f;

// The trigger whose OnTriggerLeave runs on the stack.
RE::TESFormID LeavingTrigger(std::uint32_t stackID)
{
    auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
    if (!vm) return 0;
    RE::BSAutoLock guard{ vm->runningStacksLock };
    const auto stack = vm->allRunningStacks.find(stackID);
    if (stack == vm->allRunningStacks.end() || !stack->second) return 0;
    for (const auto* frame = stack->second->top; frame; frame = frame->previousFrame) {
        const auto* function = frame->owningFunction.get();
        if (!function || function->GetIsNative()) continue;
        if (_stricmp(function->GetName().c_str(), "OnTriggerLeave") != 0 || !frame->self.is<RE::BSScript::Object>()) return 0;
        const auto object = RE::BSScript::get<RE::BSScript::Object>(frame->self);
        return object ? static_cast<RE::TESFormID>(object->GetHandle()) : 0;
    }
    return 0;
}

bool Touches(const RE::Actor& actor, const RE::TESObjectREFR& trigger)
{
    const auto* shape = trigger.extraList ? trigger.extraList->GetPrimitive() : nullptr;
    const auto* from = actor.parentCell;
    const auto* to = trigger.parentCell;
    if (!shape || trigger.refScale == 0 || !from || !to || (from != to && (!from->worldSpace || from->worldSpace != to->worldSpace))) return false;
    auto offset = actor.data.location - trigger.data.location;
    offset.z += kHalfHeight;
    RE::NiMatrix3 turn;
    turn.FromEulerAnglesXYZ(trigger.data.angle);
    const float scale = trigger.refScale * 0.01f;
    const auto along = [&](int axis, float reach) {
        const auto& own = turn.entry[axis];  // the trigger's axes are the rows
        const float middle = offset.x * own.x + offset.y * own.y + offset.z * own.z;
        return std::copysign(std::max(std::abs(middle) - reach, 0.0f), middle) / scale;
    };
    return shape->IsInside({ along(0, kHalfWidth), along(1, kHalfWidth), along(2, kHalfHeight) });
}

std::uint32_t GetSitState(RE::BSScript::IVirtualMachine&, std::uint32_t stackID, RE::Actor& actor)
{
    const auto state = static_cast<std::uint32_t>(actor.DoGetSitSleepState());
    if (state >= 1 && state <= 4) return state;
    const auto id = LeavingTrigger(stackID);
    const auto* trigger = id ? RE::TESForm::GetFormByID<RE::TESObjectREFR>(id) : nullptr;
    return trigger && Touches(actor, *trigger) ? 1 : 0;
}

bool Register(RE::BSScript::IVirtualMachine* vm)
{
    vm->BindNativeMethod("Actor", "GetSitState", GetSitState, true, false);
    return true;
}
}

void Load()
{
    const auto* papyrus = F4SE::GetPapyrusInterface();
    if (!papyrus || !papyrus->Register(Register)) spdlog::error("trigger leave: registration failed");
}
}
