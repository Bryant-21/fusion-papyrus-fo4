#pragma once

// Fusion:Geck natives for FO3/FNV systems Fallout 4 lacks.
namespace fusionpapyrus::geck::gaps {
// Plugin load: binds the natives, registers the co-save (LGAV, OHIT, WTRM, ACTR) and, at kGameDataReady, the hit and
// activate sinks and the water type hooks.
void Load();
void OnGameDataReady();
}
