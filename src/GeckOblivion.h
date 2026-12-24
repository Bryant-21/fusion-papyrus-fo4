#pragma once

// Fusion:Geck's Oblivion (TES4 / Construction Set) functions FO4 has no Papyrus form of.
namespace fusionpapyrus::geck::oblivion {
// Plugin load, before serialization::Register: binds the natives, adds the co-save handler (PC faction steal flags,
// the Oblivion gate the player came through) and listens for the player going through doors.
void Load();
void OnGameDataReady();
}
