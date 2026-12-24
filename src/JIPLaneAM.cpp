#include "pch.h"

#include "JIP.h"
#include "LaneAM.h"
#include "NVSEEvents.h"

// JIP LN LeveledListClear and SetOnControlUpEventHandler. Behaviour follows JIP LN's command; the code is ours.
namespace fusionpapyrus::jip {
namespace {
// JIP LeveledListClear: the record entries; LeveledItem/LeveledActor.Revert drops the script-added ones.
// shortcut: the entry array is left allocated (the engine owns it), only its count drops; nothing frees it later.
bool LeveledListClearBase(std::monostate, RE::TESForm* a_list)
{
    RE::TESLeveledList* list = nullptr;
    if (auto* items = a_list ? a_list->As<RE::TESLevItem>() : nullptr) list = items;
    else if (auto* actors = a_list ? a_list->As<RE::TESLevCharacter>() : nullptr) list = actors;
    if (!list) return false;
    list->baseListCount = 0;
    return true;
}
}

bool RegisterLaneAM(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    a_vm->BindNativeMethod(kScript, "LeveledListClearBase", LeveledListClearBase);
    // The same registry entry as SetEventHandler "OnControlUp:<control>" (src/NVSEEvents.cpp dispatches releases).
    a_vm->BindNativeMethod(kScript, "SetOnControlUpEventHandler", +[](std::monostate, std::string a_udf, std::int32_t a_add, std::int32_t a_control) -> std::int32_t {
        return nvse::events::SetHandler("oncontrolup:" + std::to_string(a_control), a_udf, a_add != 0, {}) ? 1 : 0;
    });
    return true;
}
}
