#pragma once

// Fusion:Geck natives that change the loaded world (SwapTextureOnRef, DisableNavMesh / EnableNavMesh) and redo the change
// when the engine rebuilds what they changed.
namespace fusionpapyrus::geck::world {
// Plugin load, before serialization::Register: binds the natives, adds the co-save handler (texture swaps, disabled
// navmeshes) and, at kGameDataReady, hooks TESObjectREFR::Set3D and listens for cell attaches.
void Load();
void OnGameDataReady();
}
