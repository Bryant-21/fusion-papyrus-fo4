#pragma once

// Render, sound, weather, light and image-space commands of Fusion:JIP, Fusion:NVSE and Fusion:JohnnyGuitar
// (src/JIPRender.cpp, src/NVSERender.cpp, src/JohnnyGuitarRender.cpp). Runtime-only, as in JIP: nothing is saved.
namespace fusionpapyrus::render {
// Sound-instance tracking and the muzzle-flash light switch hook the engine; call once at plugin load.
void Install();

bool RegisterJIP(RE::BSScript::IVirtualMachine* a_vm);
bool RegisterNVSE(RE::BSScript::IVirtualMachine* a_vm);
bool RegisterJohnnyGuitar(RE::BSScript::IVirtualMachine* a_vm);

// Shared with the JohnnyGuitar natives.
std::vector<RE::BSSoundHandle> PlayingSounds(RE::BGSSoundDescriptorForm* a_sound, RE::TESObjectREFR* a_ref);
void SetMuzzleFlashLightsDisabled(bool a_disabled);
void OnMainThread(std::function<void()> a_task);
}
