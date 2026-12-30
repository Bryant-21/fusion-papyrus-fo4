#pragma once

// Fusion:Geck: Fallout 3 / New Vegas GECK functions under their GECK names.
namespace fusionpapyrus::geck {
inline constexpr auto kScript = "Fusion:Geck";
// Plugin load: binds the natives and registers the co-save (challenges, chargen, controls, quest delays, ignore crime).
void Load();
// kGameDataReady (from Main's listener): the SetIgnoreCrime, quest-object and knockout hooks and the SayToDone sink.
void OnGameDataReady();
// kPostLoadGame: actors that were using a weapon for a script (UseWeapon) go on.
void RestoreWeaponUses();
// The interval a converted quest's GameMode timer runs at: SetQuestDelay's value, else a_fallback.
float QuestDelay(RE::TESQuest* a_quest, float a_fallback);
// Eval without parameters: Fallout 4's condition function a_function on a_subject.
float EvalCondition(RE::TESObjectREFR* a_subject, const RE::BSFixedString& a_function);
// The actor is held in a scripted conversation (StartConversation / SayToActor), the GECK's dialogue package.
bool InConversation(const RE::Actor* a_actor);
// The actor picks its package anew, unless that would only spend the one it runs.
void Reevaluate(RE::Actor* a_actor);
}

// Tag skills belong to whichever mod runs FNV/FO3 skills (B21_LegendsOfTheWasteland). It looks this export up with
// GetProcAddress at kPostLoad and hands over its getters; without one, IsPlayerTagSkill is false and
// SetPlayerTagSkill does nothing.
extern "C" __declspec(dllexport) void FusionPapyrus_SetTagSkillProvider(
    bool (*a_isTagged)(const RE::ActorValueInfo*), void (*a_setTagged)(const RE::ActorValueInfo*, bool));
