#pragma once

// JIP AddRefMapMarker / RemoveRefMapMarker: references FusionHUD draws on the Pip-Boy world map at their live position
// (vehicles). The set lives in Fusion:Store mod "FNVFormData", key "RefMapMarkers" (co-saved).
namespace fusionpapyrus::jip::refmarkers {
bool Register(RE::BSScript::IVirtualMachine* a_vm);
// True while `a_ref` is in the set. JIP's RefHasMapMarker also answers true for these refs (some mods remove a
// vehicle's marker only behind `if rRef.RefHasMapMarker`).
bool Has(const RE::TESObjectREFR* a_ref);
}

// Copies up to `a_capacity` reference form IDs of the set into `a_out`; returns how many the set holds. Any thread.
extern "C" __declspec(dllexport) std::uint32_t FusionPapyrus_GetRefMapMarkers(std::uint32_t* a_out, std::uint32_t a_capacity);
