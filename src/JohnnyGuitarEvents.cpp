#include "pch.h"

#include "JohnnyGuitarEvents.h"

#include "JohnnyGuitar.h"
#include "NVSEEvents.h"

// JohnnyGuitar's SetJohnnyOn*EventHandler over the shared handler registry of src/NVSEEvents.cpp.
namespace fusionpapyrus::johnnyguitar::events {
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
    vm.BindNativeMethod(kScript, "SetJohnnyOnStartQuestEventHandler", +[](Global, S a_udf, std::int32_t a_add, RE::TESForm* a_quest) {
        return Set(ev::kQuestStart, a_udf, a_add, { IDOf(a_quest), 0, 0 });
    });
    vm.BindNativeMethod(kScript, "SetJohnnyOnStopQuestEventHandler", +[](Global, S a_udf, std::int32_t a_add, RE::TESForm* a_quest) {
        return Set(ev::kQuestStop, a_udf, a_add, { IDOf(a_quest), 0, 0 });
    });
    vm.BindNativeMethod(kScript, "SetJohnnyOnCompleteQuestEventHandler", +[](Global, S a_udf, std::int32_t a_add, RE::TESForm* a_quest) {
        return Set(ev::kQuestComplete, a_udf, a_add, { IDOf(a_quest), 0, 0 });
    });
    vm.BindNativeMethod(kScript, "SetJohnnyOnFailQuestEventHandler", +[](Global, S a_udf, std::int32_t a_add, RE::TESForm* a_quest) {
        return Set(ev::kQuestFail, a_udf, a_add, { IDOf(a_quest), 0, 0 });
    });
    vm.BindNativeMethod(kScript, "SetJohnnyOnRenderUpdateEventHandler", +[](Global, S a_udf, std::int32_t a_add, std::int32_t a_mode) -> std::int32_t {
        return ev::SetHandler(ev::kRenderUpdate, a_udf, a_add != 0, {}, a_mode) ? 1 : 0;
    });
    return true;
}
}
