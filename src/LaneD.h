#pragma once

// FNV-gap natives of Fusion:JIP / Fusion:NVSE / Fusion:JohnnyGuitar that need FO4 systems (src/*LaneD.cpp).
namespace fusionpapyrus::jip {
bool RegisterLaneD(RE::BSScript::IVirtualMachine* a_vm);
}
namespace fusionpapyrus::nvse {
bool RegisterLaneD(RE::BSScript::IVirtualMachine* a_vm);
// After a load or on a new game: redoes the saved SetOpenKey / RemoveAllPackages edits (game thread).
void ReapplyFormEdits();
}
namespace fusionpapyrus::johnnyguitar {
bool RegisterLaneD(RE::BSScript::IVirtualMachine* a_vm);
}

// Values FNV scripts set for systems Fallout 4 draws elsewhere (load screens, the map, HUD, karma), for the mods
// that draw them (Fusion HUD and others). Each reads Fusion:Store mod "FNVFormData" (owner = the form); the
// returned string lives until the next call on that thread. Any thread.
extern "C" __declspec(dllexport) const char* FusionPapyrus_GetLoadScreenTexture(std::uint32_t a_loadScreenFormID);
extern "C" __declspec(dllexport) std::uint32_t FusionPapyrus_GetMapMarkerReputation(std::uint32_t a_markerRefID);
extern "C" __declspec(dllexport) const char* FusionPapyrus_GetMapMarkerIcon(std::uint32_t a_markerRefID);
extern "C" __declspec(dllexport) std::int32_t FusionPapyrus_GetBaseKarma(std::uint32_t a_actorBaseFormID, std::int32_t a_default);
extern "C" __declspec(dllexport) std::int32_t FusionPapyrus_GetDisabledControlsHUDFlags();
