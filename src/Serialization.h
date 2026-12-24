#pragma once
// FusionPapyrus co-save: one F4SE serialization ID ('FPAP') for the whole DLL, dispatched by
// fusionframework::cosave (framework consumer source, compiled in). Each namespace adds its handler with
// fusionframework::cosave::Add in Main.cpp, then Main calls serialization::Register exactly once.
//
// Record-type registry (four-character tags; a new one goes here before use, never reuse a tag):
//   'STOR'  Fusion:Store  (src/Store.h kRecordType)
//   'CHAL'  Fusion:Geck   challenges
//   'CGEN'  Fusion:Geck   chargen state
//   'PCTL'  Fusion:Geck   player controls
//   'ICRM'  Fusion:Geck   ignore-crime actors
//   'QDLY'  Fusion:Geck   quest script delays
//   'NVAR'  Fusion:NVSE   array_var store
//   'SKWD'  Fusion:Skyrim words of power (src/Skyrim.h)
//   'SKSH'  Fusion:Skyrim per-actor shouts
//   'SKME'  Fusion:SKSE   mod event registrations (src/SKSE.h)
//   'PFST'  Fusion:Geck   Oblivion PC faction steal flags (src/GeckOblivion.cpp)
//   'OBGT'  Fusion:Geck   Oblivion gate the player came through
//   'SFAV'  Fusion:Starfield actor-value event registrations (src/Starfield.h)
//   'SFQT'  Fusion:Starfield quest timers
//   'SFLV'  Fusion:Starfield location actor values
//   'LGAV'  Fusion:Geck   FO3/FNV legacy actor values (src/GeckGaps.cpp)
//   'OHIT'  Fusion:Geck   owner-hit registrations
//   'WTRM'  Fusion:Geck   water type remaps
//   'ACTR'  Fusion:Geck   action refs (what last activated each reference)
//   (Fusion:JIP adds no tag: aux variables and ref maps are Fusion:Store data in 'STOR', mods "JIP:Aux"/"JIP:RefMap";
//   NIF block edits are session-only, like JIP's, so src/JIPNif.cpp registers only a revert)
#include <cstdint>

namespace fusionpapyrus::serialization {
inline constexpr std::uint32_t kUniqueID = 'FPAP';
bool Register();
}
