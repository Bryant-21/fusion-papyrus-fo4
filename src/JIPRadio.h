#pragma once

// Fusion:JIP Get/SetActivatorRadioStation (src/JIPRadio.cpp): FO4 radios (ACTI with IsARadio + RADR) tuned to the
// porting tool's station TACTs, whose RADR holds the station's channel.
namespace fusionpapyrus::jip::radio {
bool Register(RE::BSScript::IVirtualMachine* a_vm);
// kPostLoadGame / kNewGame: the loaded save's station edits (Fusion:Store, mod "JIP:Radio") over the activators' own.
void ReapplyStations();
// The loaded references whose base is a radio (an ACTI with a radio receiver table entry): JohnnyGuitar's GetAllGameRadios.
std::vector<std::uint32_t> LoadedRadioRefs();
}
