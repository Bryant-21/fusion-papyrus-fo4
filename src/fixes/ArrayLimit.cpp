#include "pch.h"
#include "ArrayLimit.h"

#include "GameIDs.h"
#include "PatchRuntime.h"

namespace fusionpapyrus::fixes::arraylimit {
    namespace {
        constexpr std::uint32_t kLimit = 4096;  // keeps a runaway Add loop finite

        // The compare with 128 in each handler; the constant is its last four bytes.
        constexpr auto kCreate = std::to_array<std::uint8_t>({ 0x81, 0xFB, 0x80, 0x00, 0x00, 0x00 });
        constexpr auto kAdd = std::to_array<std::uint8_t>({ 0x81, 0xF9, 0x80, 0x00, 0x00, 0x00 });
        constexpr auto kInsert = std::to_array<std::uint8_t>({ 0x3D, 0x80, 0x00, 0x00, 0x00 });

        struct Site {
            const REL::VariantID& handler;
            std::ptrdiff_t og;
            std::ptrdiff_t ng;
            std::span<const std::uint8_t> bytes;
        };
    }

    void Install(bool a_enabled)
    {
        if (!a_enabled)
            return;
        constexpr std::string_view name = "Papyrus array limit";
        const bool og = REX::FModule::GetExecutingModule().GetFileVersion() == REL::Version(1, 10, 163, 0);
        const std::array sites{
            Site{ ids::PapyrusArrayLimit::Create, 0x186, 0x1BE, kCreate },
            Site{ ids::PapyrusArrayLimit::Add, 0x234, 0x26D, kAdd },
            Site{ ids::PapyrusArrayLimit::Insert, 0x279, 0x2B5, kInsert },
        };
        const auto address = [&](const Site& a_site) {
            return REL::Relocation<std::uintptr_t>{ a_site.handler }.address() + (og ? a_site.og : a_site.ng);
        };
        for (const auto& site : sites)
            if (!VerifySite(name, address(site), site.bytes))
                return;
        for (const auto& site : sites)
            REL::WriteSafeData(address(site) + site.bytes.size() - sizeof(kLimit), kLimit);
        spdlog::info("{} raised to {}", name, kLimit);
    }
}
