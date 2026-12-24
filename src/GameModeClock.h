#pragma once

namespace RE::BSScript { class IVirtualMachine; }

// Fusion:GameMode: the per-frame GameMode block of scripts converted from the GECK games and Oblivion.
namespace fusionpapyrus::gamemode
{
    void Load();
    bool Register(RE::BSScript::IVirtualMachine* vm);
    void Revert();
}
