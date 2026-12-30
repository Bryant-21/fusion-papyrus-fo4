#pragma once

// Game-free parts of Fusion:SKSE, so tests/ can check them on the host.
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <map>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace fusionpapyrus::skse::pure {

inline char Upper(char c) { return static_cast<char>(std::toupper(static_cast<unsigned char>(c))); }

inline std::string Lower(std::string_view s)
{
    std::string out(s);
    for (auto& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

// StringUtil.Split: tokens between any of delims' characters (matched ignoring case); empty tokens are dropped.
inline std::vector<std::string> SplitAny(std::string_view s, std::string_view delims)
{
    const auto isDelim = [&](char c) { return std::ranges::any_of(delims, [&](char d) { return Upper(d) == Upper(c); }); };
    std::vector<std::string> out;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= s.size(); ++i) {
        if (i == s.size() || isDelim(s[i])) {
            if (i > start) out.emplace_back(s.substr(start, i - start));
            start = i + 1;
        }
    }
    return out;
}

// Skyrim's form type codes (SKSE FormType.psc) by record signature, so converted scripts' comparisons hold.
// Fallout 4 records Skyrim lacks have no code (0).
inline std::int32_t SkyrimFormType(std::string_view a_signature)
{
    static constexpr std::array<std::string_view, 135> kSignatures{
        "", "TES4", "GRUP", "GMST", "KYWD", "LCRT", "AACT", "TXST", "MICN", "GLOB", "CLAS", "FACT", "HDPT", "EYES", "RACE", "SOUN",
        "ASPC", "SKIL", "MGEF", "SCPT", "LTEX", "ENCH", "SPEL", "SCRL", "ACTI", "TACT", "ARMO", "BOOK", "CONT", "DOOR", "INGR", "LIGH",
        "MISC", "APPA", "STAT", "SCOL", "MSTT", "GRAS", "TREE", "FLOR", "FURN", "WEAP", "AMMO", "NPC_", "LVLN", "KEYM", "ALCH", "IDLM",
        "NOTE", "COBJ", "PROJ", "HAZD", "SLGM", "LVLI", "WTHR", "CLMT", "SPGD", "RFCT", "REGN", "NAVI", "CELL", "REFR", "ACHR", "PMIS",
        "PARW", "PGRE", "PBEA", "PFLA", "PCON", "PBAR", "PHZD", "WRLD", "LAND", "NAVM", "TLOD", "DIAL", "INFO", "QUST", "IDLE", "PACK",
        "CSTY", "LSCR", "LVSP", "ANIO", "WATR", "EFSH", "TOFT", "EXPL", "DEBR", "IMGS", "IMAD", "FLST", "PERK", "BPTD", "ADDN", "AVIF",
        "CAMS", "CPTH", "VTYP", "MATT", "IPCT", "IPDS", "ARMA", "ECZN", "LCTN", "MESG", "RGDL", "DOBJ", "LGTM", "MUSC", "FSTP", "FSTS",
        "SMBN", "SMQN", "SMEN", "DLBR", "MUST", "DLVW", "WOOP", "SHOU", "EQUP", "RELA", "SCEN", "ASTP", "OTFT", "ARTO", "MATO", "MOVT",
        "SNDR", "DUAL", "SNCT", "SOPM", "COLL", "CLFM", "REVB"
    };
    if (a_signature.empty()) return 0;
    const auto it = std::ranges::find(kSignatures, a_signature);
    return it == kSignatures.end() ? 0 : static_cast<std::int32_t>(it - kSignatures.begin());
}

// ---- ColorComponent: 0xAARRGGBB ------------------------------------------------------------------------------------

inline std::int32_t Channel(std::int32_t a_argb, int a_shift) { return static_cast<std::int32_t>((static_cast<std::uint32_t>(a_argb) >> a_shift) & 0xFF); }

inline std::int32_t WithChannel(std::int32_t a_argb, int a_shift, std::int32_t a_value)
{
    const auto value = static_cast<std::uint32_t>(std::clamp(a_value, 0, 255)) << a_shift;
    return static_cast<std::int32_t>((static_cast<std::uint32_t>(a_argb) & ~(0xFFu << a_shift)) | value);
}

struct Hsv
{
    float h{};  // degrees, 0-360
    float s{};  // 0-1
    float v{};  // 0-1
};

inline Hsv ToHsv(std::int32_t a_argb)
{
    const float r = Channel(a_argb, 16) / 255.0f, g = Channel(a_argb, 8) / 255.0f, b = Channel(a_argb, 0) / 255.0f;
    const float max = std::max({ r, g, b }), min = std::min({ r, g, b }), delta = max - min;
    Hsv out{ 0.0f, max > 0.0f ? delta / max : 0.0f, max };
    if (delta > 0.0f) {
        if (max == r) out.h = 60.0f * std::fmod((g - b) / delta, 6.0f);
        else if (max == g) out.h = 60.0f * ((b - r) / delta + 2.0f);
        else out.h = 60.0f * ((r - g) / delta + 4.0f);
        if (out.h < 0.0f) out.h += 360.0f;
    }
    return out;
}

// Keeps the alpha of a_argb.
inline std::int32_t FromHsv(std::int32_t a_argb, Hsv a_hsv)
{
    const float h = std::fmod(std::fmod(a_hsv.h, 360.0f) + 360.0f, 360.0f);
    const float s = std::clamp(a_hsv.s, 0.0f, 1.0f), v = std::clamp(a_hsv.v, 0.0f, 1.0f);
    const float c = v * s, x = c * (1.0f - std::fabs(std::fmod(h / 60.0f, 2.0f) - 1.0f)), m = v - c;
    float r{}, g{}, b{};
    switch (static_cast<int>(h / 60.0f)) {
    case 0: r = c, g = x; break;
    case 1: r = x, g = c; break;
    case 2: g = c, b = x; break;
    case 3: g = x, b = c; break;
    case 4: r = x, b = c; break;
    default: r = c, b = x; break;
    }
    const auto byte = [m](float f) { return static_cast<std::int32_t>(std::lround((f + m) * 255.0f)); };
    std::int32_t out = WithChannel(a_argb, 16, byte(r));
    out = WithChannel(out, 8, byte(g));
    return WithChannel(out, 0, byte(b));
}

// ---- NetImmerse rotations: 3x3 matrices row by row in Skyrim's layout (a node's axes in the columns), and SKSE's
// heading, attitude and bank in degrees ------------------------------------------------------------------------------

using Matrix = std::array<float, 9>;

inline constexpr float kDegrees = 57.29577951308232f;

// R = Ry(heading) * Rz(attitude) * Rx(bank): the angles EulerToMatrix rebuilds the matrix from.
inline std::array<float, 3> MatrixToEuler(const Matrix& m)
{
    const float attitude = std::asin(std::clamp(m[3], -1.0f, 1.0f));
    if (std::fabs(m[3]) > 0.998f) return { std::atan2(m[2], m[8]) * kDegrees, std::copysign(90.0f, m[3]), 0.0f };
    return { std::atan2(-m[6], m[0]) * kDegrees, attitude * kDegrees, std::atan2(-m[5], m[4]) * kDegrees };
}

inline Matrix EulerToMatrix(float a_heading, float a_attitude, float a_bank)
{
    const float h = a_heading / kDegrees, a = a_attitude / kDegrees, b = a_bank / kDegrees;
    const float ch = std::cos(h), sh = std::sin(h), ca = std::cos(a), sa = std::sin(a), cb = std::cos(b), sb = std::sin(b);
    return { ch * ca,  sh * sb - ch * sa * cb, ch * sa * sb + sh * cb,
             sa,       ca * cb,                -ca * sb,
             -sh * ca, sh * sa * cb + ch * sb, ch * cb - sh * sa * sb };
}

// ---- mod events ----------------------------------------------------------------------------------------------------

// Registrations by event name (lower-cased: Papyrus strings ignore case) and VM handle -> callback function.
struct ModEventBook
{
    std::map<std::string, std::map<std::uint64_t, std::string>> events;

    void Register(std::uint64_t a_handle, std::string_view a_event, std::string_view a_callback)
    {
        if (a_handle && !a_event.empty() && !a_callback.empty()) events[Lower(a_event)][a_handle] = std::string(a_callback);
    }
    void Unregister(std::uint64_t a_handle, std::string_view a_event)
    {
        const auto it = events.find(Lower(a_event));
        if (it == events.end()) return;
        it->second.erase(a_handle);
        if (it->second.empty()) events.erase(it);
    }
    void UnregisterAll(std::uint64_t a_handle)
    {
        for (auto it = events.begin(); it != events.end();) {
            it->second.erase(a_handle);
            it = it->second.empty() ? events.erase(it) : std::next(it);
        }
    }
    std::vector<std::pair<std::uint64_t, std::string>> Callbacks(std::string_view a_event) const
    {
        std::vector<std::pair<std::uint64_t, std::string>> out;
        if (const auto it = events.find(Lower(a_event)); it != events.end()) out.assign(it->second.begin(), it->second.end());
        return out;
    }
};

template <class T>
void Put(std::string& out, const T& v) { out.append(reinterpret_cast<const char*>(&v), sizeof(T)); }
inline void PutString(std::string& out, std::string_view s)
{
    Put(out, static_cast<std::uint32_t>(s.size()));
    out.append(s);
}
template <class T>
bool Take(std::string_view& in, T& v)
{
    if (in.size() < sizeof(T)) return false;
    std::memcpy(&v, in.data(), sizeof(T));
    in.remove_prefix(sizeof(T));
    return true;
}
inline bool TakeString(std::string_view& in, std::string& s)
{
    std::uint32_t size{};
    if (!Take(in, size) || in.size() < size) return false;
    s.assign(in.substr(0, size));
    in.remove_prefix(size);
    return true;
}

inline std::string SaveModEvents(const ModEventBook& book)
{
    std::string out;
    for (const auto& [event, handles] : book.events) {
        for (const auto& [handle, callback] : handles) {
            Put(out, handle);
            PutString(out, event);
            PutString(out, callback);
        }
    }
    return out;
}

template <class ResolveHandle>
bool LoadModEvents(std::string_view in, ResolveHandle resolve, ModEventBook& book)
{
    std::uint64_t handle{};
    std::string event, callback;
    while (Take(in, handle) && TakeString(in, event) && TakeString(in, callback)) {
        if (const auto h = resolve(handle)) book.Register(h, event, callback);
    }
    return in.empty();
}

}
