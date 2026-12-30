#include "Settings.h"
#include "fusionframework/Paths.h"
#include "fusionframework/Require.h"
#include "fusionframework/Translations.h"
#include "UiText.h"

#include "fusionui/FusionUI.h"
#include "fusionui/modern/Theme.h"
#include "fusionui/modern/Widgets.h"

namespace fusionpapyrus::settings
{
    namespace
    {
        constexpr unsigned char kShipped[] = {
#include "FusionPapyrus.toml.h"
        };
    }

    fusionframework::config::Store& Toml()
    {
        static fusionframework::config::Store store(fusionframework::paths::GameRoot() / "Data" / "F4SE" / "Plugins" / "FusionPapyrus.toml",
            { reinterpret_cast<const char*>(kShipped), sizeof(kShipped) });
        return store;
    }
}

namespace fusionpapyrus::settingspage
{
    namespace
    {
        namespace theme = fusionui::modern::theme;
        namespace w = fusionui::modern::w;
        using fusionframework::config::Document;

        void Toggle(bool a_value, const char* a_table, const char* a_key, const std::string& a_label, const std::string& a_help)
        {
            ImGui::PushID(a_key);
            w::BeginRow(a_label, a_value);
            if (w::Switch("##on", a_value))
                settings::Toml().Update([&](Document& d) { d.Set(a_table, a_key, !a_value); });
            w::EndRow(a_help);
            ImGui::PopID();
        }

        void Seconds(std::uint32_t a_value, std::uint32_t a_default, const char* a_table, const char* a_key, const std::string& a_label,
            const std::string& a_help)
        {
            ImGui::PushID(a_key);
            w::BeginRow(a_label, a_value != a_default);
            int value = static_cast<int>(a_value);
            if (w::SliderInt("##seconds", value, 1, 3600) && value != static_cast<int>(a_value))
                settings::Toml().Update([&](Document& d) { d.Set(a_table, a_key, static_cast<std::int64_t>(value)); });
            w::EndRow(a_help);
            ImGui::PopID();
        }

        class Page final : public fusionui::Client
        {
        public:
            void Draw(const fusionui::FrameContext&) override
            {
                ImGui::SetCursorPos({ theme::Px(24), theme::Px(20) });
                ImGui::BeginChild("fusionPapyrus", { -theme::Px(24), -theme::Px(16) });
                w::Title(i18n::Text("Fusion Papyrus").c_str());
                const auto s = settings::Read(settings::Toml().Load());
                w::Muted(i18n::Text("Every switch takes effect on the next game launch.").c_str());
                w::Heading(i18n::Text("Engine fixes").c_str());
                Toggle(s.raiseObjectChangeLimit, "Fixes", "bRaiseObjectChangeLimit", i18n::Text("Keep every object change"),
                    i18n::Text("Up to 8192 objects can wait for a script to switch them on or off, move or delete them. The game forgets every one past 512."));
                Toggle(s.papyrusBufferedReads, "Fixes", "bPapyrusBufferedReads", i18n::Text("Buffered script reads"),
                    i18n::Text("Reads each loose script file into memory once instead of in many small reads. Files over 64 MiB are read as before."));
                Toggle(s.raiseArrayLimit, "Fixes", "bRaiseArrayLimit", i18n::Text("Longer script arrays"),
                    i18n::Text("Scripts of every mod can make arrays of up to 4096 entries. The game stops at 128."));
                Toggle(s.papyrusStackDumpLimit, "Fixes", "bPapyrusStackDumpLimit", i18n::Text("Limit overflow stack dumps"),
                    i18n::Text("When too many scripts wait, the game writes all of them to the Papyrus log. This writes 32 at most."));
                if (s.papyrusStackDumpLimit)
                    Seconds(s.papyrusStackDumpIntervalSeconds, 60, "Fixes", "iPapyrusStackDumpIntervalSeconds", i18n::Text("Seconds between overflow dumps"),
                        i18n::Text("How long until the next list is written, 1 to 3600 seconds."));
                w::Heading(i18n::Text("VM (experimental)").c_str());
                Toggle(s.lockProfiler, "VM", "bLockProfiler", i18n::Text("Lock profiler (FusionPapyrus.log)"),
                    i18n::Text("For mod authors: logs where scripts wait for each other."));
                if (s.lockProfiler)
                    Seconds(s.lockProfilerIntervalSeconds, 10, "VM", "iLockProfilerIntervalSeconds", i18n::Text("Seconds between profiler tables"),
                        i18n::Text("How often the profiler writes its table to the log, 1 to 3600 seconds."));
                Toggle(s.spinLockPauseFirst, "VM", "bSpinLockPauseFirst", i18n::Text("Spin with pause before sleeping"),
                    i18n::Text("Changes how the game waits for a busy lock. No gain is proven yet."));
                ImGui::EndChild();
            }
        };
        Page page;
    }

    bool FrameworkLoaded()
    {
        const auto built = fusionframework::require::kFramework.version;
        auto* module = ::GetModuleHandleA(fusionframework::require::kFramework.file);
        auto* version = module ? reinterpret_cast<std::uint32_t (*)()>(::GetProcAddress(module, fusionframework::require::kFramework.versionExport)) : nullptr;
        // Patch releases add no exports, so any patch of the same minor will do, as in require::Check.
        return version && (version() >> 20) == (built >> 20) && (version() >> 10) >= (built >> 10);
    }

    void Register()
    {
        if (!FrameworkLoaded()) {
            spdlog::info("FusionFramework.dll not loaded; no Fusion Settings page (edit FusionPapyrus.toml)");
            return;
        }
        i18n::textSource = [](std::string_view english) { return fusionframework::translations::Text(english); };
        fusionui::Register(page, { .name = "FusionPapyrusSettings", .settings = true, .settingsLabel = "Papyrus",
                                   .settingsIcon = fusionui::modern::icon::Code, .settingsCategory = "Fusion",
                                   .settingsReset = [] { settings::Toml().Reset(); } });
    }
}
