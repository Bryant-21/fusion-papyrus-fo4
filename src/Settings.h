#pragma once

#include "fusionframework/Config.h"

#include <algorithm>
#include <cstdint>

namespace fusionpapyrus::settings
{
    // FusionPapyrus.toml, read once at plugin load (every key requires a restart).
    struct Settings
    {
        bool papyrusStackDumpLimit = false;
        std::uint32_t papyrusStackDumpIntervalSeconds = 60;
        bool papyrusBufferedReads = false;
        bool raiseArrayLimit = true;
        bool raiseObjectChangeLimit = true;
        bool lockProfiler = false;
        std::uint32_t lockProfilerIntervalSeconds = 10;
        bool spinLockPauseFirst = false;
    };

    inline std::uint32_t Seconds(const fusionframework::config::Document& a_doc, const char* a_table, const char* a_key, std::uint32_t a_fallback)
    {
        return static_cast<std::uint32_t>(std::clamp<std::int64_t>(a_doc.GetInt(a_table, a_key, a_fallback), 1, 3600));
    }

    inline Settings Read(const fusionframework::config::Document& a_doc)
    {
        Settings s;
        s.papyrusStackDumpLimit = a_doc.GetBool("Fixes", "bPapyrusStackDumpLimit", s.papyrusStackDumpLimit);
        s.papyrusStackDumpIntervalSeconds = Seconds(a_doc, "Fixes", "iPapyrusStackDumpIntervalSeconds", s.papyrusStackDumpIntervalSeconds);
        s.papyrusBufferedReads = a_doc.GetBool("Fixes", "bPapyrusBufferedReads", s.papyrusBufferedReads);
        s.raiseArrayLimit = a_doc.GetBool("Fixes", "bRaiseArrayLimit", s.raiseArrayLimit);
        s.raiseObjectChangeLimit = a_doc.GetBool("Fixes", "bRaiseObjectChangeLimit", s.raiseObjectChangeLimit);
        s.lockProfiler = a_doc.GetBool("VM", "bLockProfiler", s.lockProfiler);
        s.lockProfilerIntervalSeconds = Seconds(a_doc, "VM", "iLockProfilerIntervalSeconds", s.lockProfilerIntervalSeconds);
        s.spinLockPauseFirst = a_doc.GetBool("VM", "bSpinLockPauseFirst", s.spinLockPauseFirst);
        return s;
    }

    // Data/F4SE/Plugins/FusionPapyrus.toml: one Store for the plugin load and the settings page, so writes serialise.
    fusionframework::config::Store& Toml();
}

namespace fusionpapyrus::settingspage
{
    // kPostLoad: the Fusion Settings page, only when FusionFramework.dll (the UI host) is loaded.
    void Register();

    // FusionPapyrus runs without FusionFramework.dll; a delay-loaded framework call is safe only when this holds.
    bool FrameworkLoaded();
}
