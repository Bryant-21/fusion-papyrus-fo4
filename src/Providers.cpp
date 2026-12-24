#include "pch.h"

#include "FO76Providers.h"
#include "fusionframework/Require.h"
#include "fusionpapyrus/Providers.h"

#include <map>
#include <shared_mutex>

namespace fusionpapyrus::providers {
namespace {
std::shared_mutex mutex;
std::map<std::string, const void*, std::less<>> tables;
}

const void* Find(const char* name)
{
    std::shared_lock lock(mutex);
    const auto found = tables.find(std::string_view{name});
    return found != tables.end() ? found->second : nullptr;
}
}

// Fusion mods check this with fusionframework::require::Check (Providers.h kVersion).
F4SE_EXPORT std::uint32_t FusionPapyrus_Release4()
{
    return fusionpapyrus::providers::kVersion;
}

// A plugin refuses another major version, and the export it asks is compiled in: plugins built on 2.x and 3.x headers ask
// these two, and later majors took nothing away from them. Drop each with the first release that breaks its plugins.
F4SE_EXPORT std::uint32_t FusionPapyrus_Release3()
{
    return FUSION_PACK_VERSION(3, 99, 0);
}

F4SE_EXPORT std::uint32_t FusionPapyrus_Release()
{
    return FUSION_PACK_VERSION(2, 99, 0);
}

// Plugins built on 1.x headers refuse another major version, and 2.x took nothing away from them: for them this DLL stays the
// newest 1.x. Drop it with the first release that breaks them.
F4SE_EXPORT std::uint32_t FusionPapyrus_Version()
{
    return FUSION_PACK_VERSION(1, 99, 0);
}

F4SE_EXPORT bool FusionPapyrus_Provide(const char* name, const void* table)
{
    if (!name || !*name) return false;
    {
        std::unique_lock lock(fusionpapyrus::providers::mutex);
        if (table) fusionpapyrus::providers::tables[name] = table;
        else fusionpapyrus::providers::tables.erase(std::string_view{name});
    }
    spdlog::info("provider {} {}", name, table ? "registered" : "removed");
    if (table && std::string_view{name} == fusionpapyrus::providers::kChallenges)
        fusionpapyrus::fo76::SubscribeChallenges(static_cast<const FusionPapyrus_Challenges*>(table));
    return true;
}
