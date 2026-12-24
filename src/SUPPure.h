#pragma once

// Game-free helpers behind the Fusion:SUP natives, so tests/ can check them on the host. Behaviour follows the
// SUP NVSE plugin's commands; the code is our own.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace fusionpapyrus::sup::pure {

inline bool EqualsNoCase(std::string_view a, std::string_view b)
{
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](unsigned char x, unsigned char y) { return std::tolower(x) == std::tolower(y); });
}

inline std::string_view TrimView(std::string_view s)
{
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
    return s;
}

// INI text: [section] headers, key=value lines, ';' / '#' comment lines. Names compare case-insensitively and
// keep file order; a repeated key keeps its first value.
struct Ini
{
    struct Section
    {
        std::string name;
        std::vector<std::pair<std::string, std::string>> keys;
    };
    std::vector<Section> sections;

    static Ini Parse(std::string_view a_text)
    {
        Ini ini;
        Section* current = nullptr;
        while (!a_text.empty()) {
            const auto eol = a_text.find('\n');
            auto line = TrimView(a_text.substr(0, eol));
            a_text = eol == std::string_view::npos ? std::string_view{} : a_text.substr(eol + 1);
            if (line.empty() || line.front() == ';' || line.front() == '#') continue;
            if (line.front() == '[') {
                const auto close = line.find(']');
                if (close == std::string_view::npos) continue;
                const auto name = TrimView(line.substr(1, close - 1));
                current = ini.Find(name);
                if (!current) current = &ini.sections.emplace_back(Section{ std::string(name), {} });
                continue;
            }
            const auto eq = line.find('=');
            if (!current || eq == std::string_view::npos) continue;
            const auto key = TrimView(line.substr(0, eq));
            if (std::none_of(current->keys.begin(), current->keys.end(), [&](const auto& kv) { return EqualsNoCase(kv.first, key); })) {
                current->keys.emplace_back(std::string(key), std::string(TrimView(line.substr(eq + 1))));
            }
        }
        return ini;
    }

    Section* Find(std::string_view a_section)
    {
        for (auto& s : sections) {
            if (EqualsNoCase(s.name, a_section)) return &s;
        }
        return nullptr;
    }

    std::optional<std::string> Get(std::string_view a_section, std::string_view a_key)
    {
        if (const auto* s = Find(a_section)) {
            for (const auto& [k, v] : s->keys) {
                if (EqualsNoCase(k, a_key)) return v;
            }
        }
        return std::nullopt;
    }
};

// Leading number of an INI value (strtod rules), nullopt when there is none.
inline std::optional<double> ParseNumber(const std::string& a_value)
{
    char* end = nullptr;
    const double d = std::strtod(a_value.c_str(), &end);
    return end == a_value.c_str() ? std::nullopt : std::optional<double>(d);
}

// SUP RoundAlt: value * 10^precision truncated (after +0.5 when round == 1), then divided back.
inline float RoundAlt(float a_value, std::int32_t a_precision, std::int32_t a_round)
{
    const float mult = a_precision > 0 ? std::pow(10.0f, static_cast<float>(a_precision)) : 1.0f;
    const float add = a_round == 1 ? 0.5f : 0.0f;
    return static_cast<float>(static_cast<std::int32_t>(a_value * mult + add)) / mult;
}

// Heading from (x, y) facing a_dir degrees to the target, in -180..180 (game convention: 0 = +Y, clockwise).
inline float HeadingAngle(float a_x, float a_y, float a_dir, float a_targetX, float a_targetY)
{
    constexpr double radToDeg = 180.0 / 3.14159265358979323846;

    const double dx = static_cast<double>(a_targetX) - a_x;
    const double dy = static_cast<double>(a_targetY) - a_y;

    // atan2 gives 180 degrees for a dy of -0.0, so the same point needs its own case.
    const double bearing = dx == 0.0 && dy == 0.0 ? 0.0 : std::atan2(dx, dy) * radToDeg;
    return static_cast<float>(std::remainder(bearing - a_dir, 360.0));
}

// SUP GetFileTimeSTR text: mode 1 = "MM/DD/YYYY  hh:mm", anything else "DD/MM/YYYY  hh:mm".
inline std::string FileTimeText(int a_year, int a_month, int a_day, int a_hour, int a_minute, std::int32_t a_mode)
{
    return a_mode == 1 ? std::format("{:02}/{:02}/{}  {:02}:{:02}", a_month, a_day, a_year, a_hour, a_minute)
                       : std::format("{:02}/{:02}/{}  {:02}:{:02}", a_day, a_month, a_year, a_hour, a_minute);
}
}
