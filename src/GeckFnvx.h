#pragma once

// Fusion:Geck natives for GECK commands the porting tool could not lower to Fallout 4 calls.
namespace fusionpapyrus::geck::fnvx {
// Plugin load: binds the natives and clears AlwaysShowActorSubtitles on every load (co-save revert).
void Load();
// kGameDataReady: the subtitle hook AlwaysShowActorSubtitles needs and the FNV misc stats GetPCMiscStat reads.
void OnGameDataReady();
}
