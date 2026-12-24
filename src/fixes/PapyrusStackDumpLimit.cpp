#include "fusionframework/Game.h"
#include "PapyrusStackDumpLimit.h"
#include "PatchRuntime.h"
#include "../GameIDs.h"

#include <chrono>
#include <utility>

namespace fusionpapyrus::fixes::stackdump
{
    namespace
    {
        using VmCall = void (*)(void*);
        using StackCall = void (*)(void*, void*);
        using PendingCall = void (*)(void*, const void*, void*);
        std::array<std::uintptr_t, 4> g_original{};
        Limiter g_limiter;
        std::uint64_t g_intervalMs = 60000;
        thread_local bool g_overflow = false;
        thread_local std::uint32_t* g_remaining = nullptr;

        void StackHook(void* a_stack, void* a_logger)
        {
            if (!g_remaining || TakeStack(*g_remaining))
                reinterpret_cast<StackCall>(g_original[0])(a_stack, a_logger);
        }

        void PendingHook(void* a_stack, const void* a_query, void* a_logger)
        {
            if (!g_remaining || TakeStack(*g_remaining))
                reinterpret_cast<PendingCall>(g_original[1])(a_stack, a_query, a_logger);
        }

        void DumpHook(void* a_vm)
        {
            if (!g_overflow) {
                reinterpret_cast<VmCall>(g_original[2])(a_vm);
                return;
            }
            const auto now = static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count());
            if (!g_limiter.TryBegin(now, g_intervalMs))
                return;
            std::uint32_t remaining = kMaxStacks;
            auto* previous = std::exchange(g_remaining, &remaining);
            // shortcut: the engine still walks its containers; replace the walker only if profiling shows it dominates after the log cap.
            reinterpret_cast<VmCall>(g_original[2])(a_vm);
            g_remaining = previous;
            spdlog::info("Papyrus overflow dump: {} stacks logged (cap {})", kMaxStacks - remaining, kMaxStacks);
        }

        void OverflowHook(void* a_vm)
        {
            const auto previous = std::exchange(g_overflow, true);
            reinterpret_cast<VmCall>(g_original[3])(a_vm);
            g_overflow = previous;
        }
    }

    void Install(bool a_enabled, std::uint32_t a_intervalSeconds)
    {
        if (!a_enabled)
            return;
        const auto runtime = REX::FModule::GetExecutingModule().GetFileVersion();
        const bool og = runtime == REL::Version(1, 10, 163, 0);
        if (!og && runtime != REL::Version(1, 10, 984, 0) && runtime != REL::Version(1, 11, 221, 0) && runtime != REL::Version(1, 11, 240, 0)) {
            spdlog::warn("Papyrus stack dumps: runtime not verified; no hooks installed");
            return;
        }
        using namespace fusionpapyrus::ids::PapyrusStackDumpLimit;
        const std::array targets{
            REL::Relocation<std::uintptr_t>{ Stack }.address(), REL::Relocation<std::uintptr_t>{ Pending }.address(),
            REL::Relocation<std::uintptr_t>{ Dump }.address(), REL::Relocation<std::uintptr_t>{ RE::ID::GameScript::GameVM::HandleOverflows }.address() };
        const std::array hooks{ reinterpret_cast<std::uintptr_t>(&StackHook), reinterpret_cast<std::uintptr_t>(&PendingHook),
            reinterpret_cast<std::uintptr_t>(&DumpHook), reinterpret_cast<std::uintptr_t>(&OverflowHook) };
        const auto bytes = EntryBytes(og);
        for (std::size_t i = 0; i < targets.size(); ++i)
            if (!VerifySite("Papyrus stack dumps", targets[i], bytes[i]))
                return;
        g_intervalMs = static_cast<std::uint64_t>(a_intervalSeconds) * 1000;
        if (!Detour("Papyrus stack dumps", targets, hooks, g_original))
            return;
        spdlog::info("Papyrus overflow dump limit installed: {} seconds, {} stacks", a_intervalSeconds, kMaxStacks);
    }
}
