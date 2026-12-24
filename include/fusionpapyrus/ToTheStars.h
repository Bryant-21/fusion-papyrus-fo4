#pragma once
// B21_ToTheStars interface: the Starfield-system state behind Fusion:Starfield natives (affinity, condition forms,
// crew, ships, planets, the mission board). FusionPapyrus binds the natives and calls B21_ToTheStars.dll through this table;
// B21_ToTheStars owns the systems and their catalogs (F4SE/Plugins/B21_ToTheStars/Affinity.json, ConditionForms.json).
//
// Provider side (B21_ToTheStars.dll): add_includedirs("<fusion-papyrus-fo4>/include") and export
//     extern "C" __declspec(dllexport) const B21TTS_Interface* B21TTS_GetInterface(std::uint32_t version);
// returning a static table for every version it supports (1 .. B21TTS_INTERFACE_VERSION), null for any other.
// FusionPapyrus asks once for its B21TTS_INTERFACE_VERSION at F4SE kPostLoad (every plugin is loaded by then). A
// missing DLL or export, a null table or a null field makes that native return its neutral value (False, 0, None;
// GetGravityScale 1.0) and log once.
// Versioning: a released version's layout never changes. A new version appends fields and bumps
// B21TTS_INTERFACE_VERSION, so one table serves every version up to its own.
// Threads: every callback runs on a Papyrus VM thread. A callback that must touch game state on the main thread
// queues that work itself (F4SE TaskInterface) and returns.
#include <cstdint>

namespace RE {
class Actor;
class BGSKeyword;
class TESForm;
class TESObjectREFR;
}

inline constexpr std::uint32_t B21TTS_INTERFACE_VERSION = 2;

struct B21TTS_Interface
{
    // AffinityEvent.Send. affinityEvent is the AFFE's stand-in form (Affinity.json "stand_in"); target may be null.
    void (*affinityEventSend)(RE::TESForm* affinityEvent, RE::TESObjectREFR* target);
    // Actor.AddPassiveAffinity. Starfield accepts positive amounts only.
    void (*addPassiveAffinity)(RE::Actor* actor, float amount);
    // ConditionForm.IsTrue. conditionForm is the CNDF's stand-in form (ConditionForms.json "stand_in"); subject
    // (akRefObject) and target (akTargetObject) may be null.
    bool (*conditionFormIsTrue)(RE::TESForm* conditionForm, RE::TESObjectREFR* subject, RE::TESObjectREFR* target);
    // ObjectReference.AssignCrew / UnassignCrew: assignment is the ship (or outpost) reference.
    void (*assignCrew)(RE::TESObjectREFR* assignment, RE::Actor* crewMember);
    void (*unassignCrew)(RE::TESObjectREFR* assignment, RE::Actor* crewMember);
    // Game.AddToAvailableCrew (true when added) / Game.RemoveFromAvailableCrew.
    bool (*addToAvailableCrew)(RE::Actor* actor);
    void (*removeFromAvailableCrew)(RE::Actor* actor);
    // Actor.GetCrewAssignment: the reference the crew member is assigned to, or null.
    RE::TESObjectREFR* (*getCrewAssignment)(RE::Actor* actor);
    // ObjectReference.GetCurrentShipRef: the ship the reference is on, or null. Scripts here type
    // a SpaceshipReference as Actor.
    RE::Actor* (*getCurrentShipRef)(RE::TESObjectREFR* ref);
    // ObjectReference.GetCurrentPlanet and Location.GetCurrentPlanet (one global): refOrLocation is a TESObjectREFR
    // or a BGSLocation; returns the planet's stand-in form, or null.
    RE::TESForm* (*getCurrentPlanet)(RE::TESForm* refOrLocation);
    // ObjectReference.GetGravityScale: 1.0 is Earth-like.
    float (*getGravityScale)(RE::TESObjectREFR* ref);

    // Version 2.
    // Game.ShowMissionBoardMenu: opens the mission board on the available missions, those with filterKeyword when
    // it is not null; faction (-1 none, 0-9) is Starfield's board theme. Returns at once.
    void (*showMissionBoardMenu)(RE::BGSKeyword* filterKeyword, std::int32_t faction);
};

namespace fusionpapyrus::tothestars {
inline constexpr auto kModule = L"B21_ToTheStars.dll";
inline constexpr auto kExport = "B21TTS_GetInterface";
using GetInterfaceFn = const B21TTS_Interface* (*)(std::uint32_t version);
}
