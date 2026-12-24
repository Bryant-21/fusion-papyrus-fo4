#pragma once

struct FusionPapyrus_Challenges;

// Fusion:FO76 natives that call a mod's provider (Providers.h), plus FO76 natives migrated from B21 mods.
namespace fusionpapyrus::fo76 {
bool RegisterProviders(RE::BSScript::IVirtualMachine* a_vm);
void SubscribeChallenges(const FusionPapyrus_Challenges* a_table);
}
