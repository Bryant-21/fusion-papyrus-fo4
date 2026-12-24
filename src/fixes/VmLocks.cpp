#include "VmLocks.h"
#include "PatchRuntime.h"
#include "SpinLock.h"
#include "../GameIDs.h"

#include <memory>
#include <thread>

namespace fusionpapyrus::fixes::vmlocks
{
    namespace
    {
        std::uintptr_t g_original = 0;
        std::atomic<std::uintptr_t> g_vm{ 0 };
        std::unique_ptr<spinlock::Stats[]> g_stats;

        template <bool Profile, bool PauseFirst>
        void LockHook(spinlock::Word* a_lock, const char*)
        {
            const auto self = static_cast<std::uint32_t>(::GetCurrentThreadId());
            if constexpr (!Profile) {
                spinlock::Lock<PauseFirst>(*a_lock, self);
            } else {
                LARGE_INTEGER start, end;
                ::QueryPerformanceCounter(&start);
                const auto waits = spinlock::Lock<PauseFirst>(*a_lock, self);
                ::QueryPerformanceCounter(&end);
                const auto bucket = spinlock::Bucket(reinterpret_cast<std::uintptr_t>(a_lock), g_vm.load(std::memory_order_relaxed));
                g_stats[bucket].Add(waits, static_cast<std::uint64_t>(end.QuadPart - start.QuadPart));
            }
        }

        void Report(std::uint32_t a_intervalSeconds)
        {
            LARGE_INTEGER frequency, last, now;
            ::QueryPerformanceFrequency(&frequency);
            ::QueryPerformanceCounter(&last);
            for (;;) {
                ::Sleep(a_intervalSeconds * 1000);
                ::QueryPerformanceCounter(&now);
                const auto rows = spinlock::TakeRows({ g_stats.get(), spinlock::kBucketCount });
                const double seconds = static_cast<double>(now.QuadPart - last.QuadPart) / frequency.QuadPart;
                last = now;
                if (!rows.empty())
                    spdlog::info("{}", spinlock::FormatTable(rows, seconds, static_cast<double>(frequency.QuadPart)));
            }
        }
    }

    void Install(bool a_profiler, std::uint32_t a_intervalSeconds, bool a_pauseFirst)
    {
        if (!a_profiler && !a_pauseFirst)
            return;
        const auto site = REL::Relocation<std::uintptr_t>{ RE::ID::BSSpinLock::lock }.address();
        if (!VerifySite("Spin lock hook", site, spinlock::kLockPrologue))
            return;
        void* hook = a_profiler ? (a_pauseFirst ? reinterpret_cast<void*>(&LockHook<true, true>) : reinterpret_cast<void*>(&LockHook<true, false>)) :
                                  reinterpret_cast<void*>(&LockHook<false, true>);
        if (a_profiler)
            g_stats = std::make_unique<spinlock::Stats[]>(spinlock::kBucketCount);
        if (!fusionframework::hooks::Install(fusionframework::hooks::Hook{ site, hook, reinterpret_cast<void**>(&g_original) }, "Spin lock hook"))
            return;
        if (a_profiler)
            std::thread(Report, a_intervalSeconds).detach();
        spdlog::info("Spin lock hook installed: profiler {} ({} s), pause-first {}", a_profiler ? "on" : "off", a_intervalSeconds,
            a_pauseFirst ? "on" : "off");
    }

    void OnGameDataReady()
    {
        if (!g_stats)
            return;
        auto* game = RE::GameVM::GetSingleton();
        const auto vm = game ? reinterpret_cast<std::uintptr_t>(game->GetVM().get()) : 0;
        g_vm.store(vm, std::memory_order_relaxed);
        spdlog::info("Lock profiler: VM at {:X}", vm);
    }
}
