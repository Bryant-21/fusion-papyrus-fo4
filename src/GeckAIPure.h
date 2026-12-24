#pragma once

// Host-testable part of Fusion:Geck's GetCurrentAIPackage / GetCurrentAIProcedure (src/GeckAI.cpp).
#include <array>
#include <optional>

namespace fusionpapyrus::geck::ai::pure {
// Fallout 4's own condition functions answer in the GECK's codes, but a converted package is a template package: its
// package code is -1, and its procedure is -1 until its tree is done (then 17, Done). The rest of an actor's state fills
// in what FO3 / FNV would answer.
struct ActorAI {
    float engine{ -1.0F };          // Fallout 4's own answer
    std::optional<int> sourceType;  // the FO3 / FNV PKDT type of the converted package the actor runs
    bool inCombat{};
    bool inConversation{};  // a Fusion:Geck NPC conversation (StartConversation / SayToActor)
    bool sleeping{};
    bool fleeing{};
};

// GetCurrentAIPackage's code of each PKDT type, 0 Find .. 16 Use Weapon.
inline constexpr std::array<int, 17> kPackageCodes{ 0, 1, 2, 3, 4, 13, 14, 15, 16, 17, 18, 19, 36, 37, 35, 34, 33 };
inline constexpr int kCombatPackage = 5;
inline constexpr int kDialoguePackage = 6;
inline constexpr int kDialogueType = 15;
inline constexpr int kDialogueProcedure = 4;
inline constexpr int kSleepProcedure = 8;
inline constexpr int kFleeProcedure = 16;
inline constexpr int kDialogueActivateProcedure = 43;

inline int PackageCode(const ActorAI& a)
{
    if (a.inCombat) return kCombatPackage;
    if (a.inConversation) return kDialoguePackage;
    if (a.sourceType && *a.sourceType >= 0 && *a.sourceType < static_cast<int>(kPackageCodes.size())) return kPackageCodes[*a.sourceType];
    return static_cast<int>(a.engine);
}

inline int ProcedureCode(const ActorAI& a)
{
    if (a.inConversation) return kDialogueProcedure;
    if (a.fleeing) return kFleeProcedure;
    if (a.sleeping) return kSleepProcedure;
    if (a.engine >= 0.0F) return static_cast<int>(a.engine);
    // A converted Dialogue package runs until its talk starts: the GECK's Dialogue Activate.
    if (a.sourceType == kDialogueType) return kDialogueActivateProcedure;
    return -1;
}
}
