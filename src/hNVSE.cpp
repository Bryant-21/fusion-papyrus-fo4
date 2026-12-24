#include "pch.h"

#include "hNVSE.h"
#include "NVSE.h"

// hNVSE (DuncanWasHere) commands: SetWorldspaceMapBounds and GetCellRegions. Behaviour follows hNVSE; the code is ours.
// Bound non-tasklet: they run on the main thread.
namespace fusionpapyrus::hnvse {
namespace {
using Global = std::monostate;

// WORLD_MAP_DATA is the WRLD MNAM: the cell rectangle the world map shows. The map menu reads it when it opens.
void SetWorldspaceMapBounds(Global, RE::TESWorldSpace* a_world, std::int32_t a_nwX, std::int32_t a_nwY, std::int32_t a_seX, std::int32_t a_seY)
{
    if (!a_world) return;
    auto& map = a_world->worldMapData;
    map.nwCellX = static_cast<std::int16_t>(a_nwX);
    map.nwCellY = static_cast<std::int16_t>(a_nwY);
    map.seCellX = static_cast<std::int16_t>(a_seX);
    map.seCellY = static_cast<std::int16_t>(a_seY);
}

// The cell's own region list (CELL XCLR) as an array_var; a cell without one, or an interior, gives an empty array.
std::int32_t GetCellRegions(Global, RE::TESObjectCELL* a_cell)
{
    std::vector<nvse::pure::Element> regions;
    if (auto* list = a_cell ? a_cell->GetRegionList(false) : nullptr) {
        for (auto* region : *list) {
            if (region) regions.emplace_back(nvse::pure::FormRef{ region->GetFormID() });
        }
    }
    std::scoped_lock lock(nvse::ArrayLock());
    return nvse::Arrays().FromValues(regions);
}
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    vm.BindNativeMethod(kScript, "SetWorldspaceMapBounds", SetWorldspaceMapBounds, false, false);
    vm.BindNativeMethod(kScript, "GetCellRegions", GetCellRegions, false, false);
    return true;
}
}
