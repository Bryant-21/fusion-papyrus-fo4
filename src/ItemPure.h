#pragma once

// Game-free rules behind Fusion:Items / Fusion:Weapons, so tests/ can check them on the host.
#include <algorithm>
#include <cstdint>
#include <vector>

namespace fusionpapyrus::gameplay::pure {

inline constexpr std::uint32_t kNoStack = 0xFFFFFFFF;

// Papyrus instance index: 0..n-1 picks that stack of the item, any negative value the equipped stack.
inline std::uint32_t SelectStack(const std::vector<bool>& a_equipped, std::int32_t a_index)
{
    if (a_index < 0) {
        const auto it = std::ranges::find(a_equipped, true);
        return it == a_equipped.end() ? kNoStack : static_cast<std::uint32_t>(it - a_equipped.begin());
    }
    return static_cast<std::size_t>(a_index) < a_equipped.size() ? static_cast<std::uint32_t>(a_index) : kNoStack;
}

// ModifyModDataFunctor slot: the engine's own AttachModToInventoryItem passes 0 to attach and -1 to remove.
inline std::int8_t ModSlotIndex(bool a_attach)
{
    return a_attach ? 0 : -1;
}

// TESObjectWEAP::InstanceData::flags bit read by TESObjectWEAP::IsAutomaticWeapon (F4SE's
// InstanceData.Flag_Automatic = 0x4000 is a different bit).
inline constexpr std::uint32_t kWeaponFlagAutomatic = 0x8000;

inline bool IsAutomaticFlags(std::uint32_t a_flags)
{
    return (a_flags & kWeaponFlagAutomatic) != 0;
}

// GUN_STATE values (ActorState::gunState).
enum class GunState : std::uint32_t
{
    kDrawn = 0, kRelaxed = 1, kBlocked = 2, kAlert = 3, kReloading = 4,
    kThrowing = 5, kSighted = 6, kFire = 7, kFireSighted = 8
};

inline bool IsSighted(GunState a_state) { return a_state == GunState::kSighted || a_state == GunState::kFireSighted; }
inline bool IsFiring(GunState a_state) { return a_state == GunState::kFire || a_state == GunState::kFireSighted; }
}
