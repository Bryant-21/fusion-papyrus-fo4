#pragma once

// Converted FO3/FNV force greets run once per visit, as FO3 runs a force greet once per package start. The converter
// puts a latch first in each force greet's conditions (GetGlobalValue(<prefix>_GreetSpent_<package>) == 0): the greet
// is spent when the speaker starts a greeting on it, and back once the player has left (distance, cell), or the next
// game day for a Once Per Day package. A greeter idle next to the player on its force greet with no conversation is
// activated, once per package run.
namespace fusionpapyrus::geck::greet {
// Plugin load, before serialization::Register: the co-save handler (spent greets).
void Load();
// kGameDataReady: the greeting and package sinks and the tick.
void OnGameDataReady();
}
