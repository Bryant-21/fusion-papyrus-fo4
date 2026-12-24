#pragma once

// Fusion:Skyrim: Skyrim SE base-script functions Fallout 4 lacks or changed.
namespace fusionpapyrus::skyrim {
inline constexpr auto kScript = "Fusion:Skyrim";
bool Register(RE::BSScript::IVirtualMachine* a_vm);

// fusionframework::cosave handler: words of power, per-actor shouts, shout cooldowns, player controls, update / LOS /
// tracked-stats registrations.
inline constexpr std::uint32_t kWordRecord = 'SKWD';
inline constexpr std::uint32_t kShoutRecord = 'SKSH';
inline constexpr std::uint32_t kRecoveryRecord = 'SKVR';
inline constexpr std::uint32_t kControlsRecord = 'SKPC';
inline constexpr std::uint32_t kUpdateRecord = 'SKUP';
inline constexpr std::uint32_t kLosRecord = 'SKLS';
inline constexpr std::uint32_t kTrackedStatsRecord = 'SKTS';
void Save(const F4SE::SerializationInterface* a_intfc);
bool LoadRecord(const F4SE::SerializationInterface* a_intfc, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length);
void Revert();
// SkyrimCart.cpp: carts drawn by a horse, and who rides in them.
namespace cart {
void Register(RE::BSScript::IVirtualMachine& a_vm);
void Connect();  // F4SE kPostLoad
void Revert();
}
// F4SE kGameDataReady, before any save loads: Skyrim's stats join Fallout 4's stat manager.
void OnGameDataReady();
}

// A shout mod (one that runs the player's shouts) reads the Skyrim shout state with these, looked up with
// GetProcAddress after kPostLoad, and may own shout cooldowns: with a provider, Get/SetVoiceRecoveryTime go to it.
extern "C" __declspec(dllexport) bool FusionPapyrus_IsWordUnlocked(std::uint32_t a_wordFormID);
// Taught (a word wall, a quest), whether or not a dragon soul has unlocked it yet.
extern "C" __declspec(dllexport) bool FusionPapyrus_IsWordKnown(std::uint32_t a_wordFormID);
// The player spends a dragon soul on a word (the shout mod's menu); also teaches it.
extern "C" __declspec(dllexport) void FusionPapyrus_UnlockWord(std::uint32_t a_wordFormID);
extern "C" __declspec(dllexport) bool FusionPapyrus_IsShoutKnown(std::uint32_t a_actorFormID, std::uint32_t a_shoutFormID);
extern "C" __declspec(dllexport) void FusionPapyrus_SetShoutProvider(float (*a_getRecovery)(RE::Actor*), void (*a_setRecovery)(RE::Actor*, float));
