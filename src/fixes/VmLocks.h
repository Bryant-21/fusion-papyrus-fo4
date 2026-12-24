#pragma once

#include <cstdint>

namespace fusionpapyrus::fixes::vmlocks
{
    // One BSSpinLock::Lock detour serves both switches; with both off nothing is hooked.
    void Install(bool a_profiler, std::uint32_t a_intervalSeconds, bool a_pauseFirst);
    // kGameDataReady: the VM exists, so the profiler can split its locks by offset.
    void OnGameDataReady();
}
