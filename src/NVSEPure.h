#pragma once

// Game-free helpers behind the Fusion:NVSE natives (strings, format strings, math, NVSE arrays), so tests/ can
// check them on the host. Behaviour follows xNVSE's documented semantics; the code is our own,
// except the vector and quaternion maths.
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <compare>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <functional>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

namespace fusionpapyrus::nvse::pure {

// ---------------------------------------------------------------------------------------------------------
// Strings. NVSE positions are byte offsets; howMany/numChars -1 means "to the end".
// ---------------------------------------------------------------------------------------------------------

inline char Lower(char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
inline char Upper(char c) { return static_cast<char>(std::toupper(static_cast<unsigned char>(c))); }

inline std::string ToLowerCopy(std::string_view s)
{
    std::string out(s);
    std::ranges::transform(out, out.begin(), Lower);
    return out;
}

inline std::string ToUpperCopy(std::string_view s)
{
    std::string out(s);
    std::ranges::transform(out, out.begin(), Upper);
    return out;
}

inline int CompareNoCase(std::string_view a, std::string_view b)
{
    const auto n = std::min(a.size(), b.size());
    for (std::size_t i = 0; i < n; ++i) {
        const int d = Lower(a[i]) - Lower(b[i]);
        if (d) return d < 0 ? -1 : 1;
    }
    return a.size() == b.size() ? 0 : (a.size() < b.size() ? -1 : 1);
}

// sv_Compare: compares the format-string text against the string variable (that order), -1/0/1.
inline std::int32_t Compare(std::string_view text, std::string_view stringVar, bool caseSensitive)
{
    if (!caseSensitive) return CompareNoCase(text, stringVar);
    const int c = text.compare(stringVar);
    return c < 0 ? -1 : (c > 0 ? 1 : 0);
}

// Clamps (start, count) to s; returns {start, count} or nullopt when start is past the end.
inline std::optional<std::pair<std::size_t, std::size_t>> Span(std::string_view s, std::int32_t start, std::int32_t count)
{
    if (start < 0 || static_cast<std::size_t>(start) >= s.size()) return std::nullopt;
    const auto st = static_cast<std::size_t>(start);
    std::size_t n = count < 0 ? s.size() - st : static_cast<std::size_t>(count);
    n = std::min(n, s.size() - st);
    return std::pair{ st, n };
}

inline std::string SubString(std::string_view s, std::int32_t start, std::int32_t count)
{
    const auto span = Span(s, start, count);
    return span ? std::string(s.substr(span->first, span->second)) : std::string();
}

inline std::string Erase(std::string_view s, std::int32_t start, std::int32_t count)
{
    std::string out(s);
    if (const auto span = Span(s, start, count)) out.erase(span->first, span->second);
    return out;
}

inline std::string Insert(std::string_view s, std::string_view toInsert, std::int32_t pos)
{
    std::string out(s);
    if (pos >= 0 && static_cast<std::size_t>(pos) <= out.size()) out.insert(static_cast<std::size_t>(pos), toInsert);
    return out;
}

inline std::int32_t Find(std::string_view s, std::string_view toFind, std::int32_t start, std::int32_t count, bool caseSensitive)
{
    const auto span = Span(s, start, count);
    if (!span) return -1;
    std::string hay(s.substr(span->first, span->second));
    std::string needle(toFind);
    if (!caseSensitive) {
        hay = ToLowerCopy(hay);
        needle = ToLowerCopy(needle);
    }
    const auto pos = hay.find(needle);
    return pos == std::string::npos ? -1 : static_cast<std::int32_t>(pos + span->first);
}

inline std::int32_t Count(std::string_view s, std::string_view toFind, std::int32_t start, std::int32_t count, bool caseSensitive)
{
    const auto span = Span(s, start, count);
    if (!span || toFind.empty()) return 0;
    std::string hay(s.substr(span->first, span->second));
    std::string needle(toFind);
    if (!caseSensitive) {
        hay = ToLowerCopy(hay);
        needle = ToLowerCopy(needle);
    }
    std::int32_t n = 0;
    for (auto pos = hay.find(needle); pos != std::string::npos; pos = hay.find(needle, pos + needle.size())) ++n;
    return n;
}

// sv_Replace: findAndReplace is "toFind|replaceWith"; replaces up to howMany (-1 all) inside the span.
inline std::string Replace(std::string_view s, std::string_view findAndReplace, std::int32_t start, std::int32_t count,
                           bool caseSensitive, std::int32_t howMany, std::int32_t* replaced = nullptr)
{
    if (replaced) *replaced = 0;
    const auto bar = findAndReplace.find('|');
    const auto span = Span(s, start, count);
    if (bar == std::string_view::npos || !span) return std::string(s);
    const auto toFind = findAndReplace.substr(0, bar);
    const auto with = findAndReplace.substr(bar + 1);
    if (toFind.empty()) return std::string(s);
    std::string region(s.substr(span->first, span->second));
    std::string out;
    std::size_t pos = 0;
    std::int32_t n = 0;
    while (howMany < 0 || n < howMany) {
        const auto hit = caseSensitive ? region.find(toFind, pos) : ToLowerCopy(region).find(ToLowerCopy(toFind), pos);
        if (hit == std::string::npos) break;
        out.append(region, pos, hit - pos).append(with);
        pos = hit + toFind.size();
        ++n;
    }
    out.append(region, pos, std::string::npos);
    if (replaced) *replaced = n;
    return std::string(s.substr(0, span->first)) + out + std::string(s.substr(span->first + span->second));
}

inline std::int32_t GetChar(std::string_view s, std::int32_t pos)
{
    return pos >= 0 && static_cast<std::size_t>(pos) < s.size() ? static_cast<unsigned char>(s[static_cast<std::size_t>(pos)]) : -1;
}

inline double ToNumeric(std::string_view s, std::int32_t start)
{
    if (start < 0 || static_cast<std::size_t>(start) > s.size()) return 0.0;
    const std::string tail(s.substr(static_cast<std::size_t>(start)));
    return std::strtod(tail.c_str(), nullptr);
}

// ToNumber: decimal, or hex when asked or when the text starts with 0x. Errors give 0.
inline double ToNumber(std::string_view s, bool hex, bool* error = nullptr)
{
    std::string text(s);
    char* end = nullptr;
    double out = 0;
    const bool isHex = hex || (text.size() > 1 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X'));
    if (isHex) {
        out = static_cast<double>(std::strtoul(text.c_str(), &end, 16));
    } else {
        out = std::strtod(text.c_str(), &end);
    }
    const bool bad = text.empty() || (end && *end && !std::isspace(static_cast<unsigned char>(*end)));
    if (error) *error = bad;
    return bad ? 0.0 : out;
}

inline std::string Trim(std::string_view s)
{
    const auto ws = [](char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; };
    std::size_t a = 0, b = s.size();
    while (a < b && ws(s[a])) ++a;
    while (b > a && ws(s[b - 1])) --b;
    return std::string(s.substr(a, b - a));
}

inline std::string Percentify(std::string_view s)
{
    std::string out;
    for (const char c : s) {
        out += c;
        if (c == '%') out += '%';
    }
    return out;
}

// sv_Split: by default any character of delims splits and empty pieces are dropped; with abSingleDelimiter the
// whole delims string is one separator and empty pieces are kept.
inline std::vector<std::string> Split(std::string_view s, std::string_view delims, bool singleDelimiter)
{
    std::vector<std::string> out;
    if (singleDelimiter) {
        if (delims.empty()) {
            out.emplace_back(s);
            return out;
        }
        std::size_t pos = 0;
        for (auto hit = s.find(delims); hit != std::string_view::npos; hit = s.find(delims, pos)) {
            out.emplace_back(s.substr(pos, hit - pos));
            pos = hit + delims.size();
        }
        out.emplace_back(s.substr(pos));
        return out;
    }
    std::string cur;
    for (const char c : s) {
        if (delims.find(c) != std::string_view::npos) {
            if (!cur.empty()) out.push_back(std::move(cur));
            cur.clear();
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) out.push_back(std::move(cur));
    return out;
}

inline std::string NumToHex(std::uint32_t value, std::int32_t width, bool prefix)
{
    width = std::clamp(width, 0, 8);
    char buffer[16]{};
    std::snprintf(buffer, sizeof(buffer), "%0*X", width, value);
    return (prefix ? "0x" : "") + std::string(buffer);
}

inline std::string IntToBin(std::uint32_t value, std::int32_t width, bool prefix)
{
    width = std::clamp(width, 0, 32);
    std::string bits;
    for (std::uint32_t v = value; v; v >>= 1) bits.insert(bits.begin(), static_cast<char>('0' + (v & 1)));
    if (bits.empty()) bits = "0";
    if (static_cast<std::int32_t>(bits.size()) < width) bits.insert(0, static_cast<std::size_t>(width) - bits.size(), '0');
    return (prefix ? "0b" : "") + bits;
}

inline bool ValidateRegex(const std::string& pattern, std::string* error = nullptr)
{
    try {
        std::regex re(pattern);
        return true;
    } catch (const std::regex_error& e) {
        if (error) *error = e.what();
        return false;
    }
}

// DirectInput scan codes (0-255) and NVSE mouse codes (256 left .. 263, 264/265 wheel up/down).
inline std::string KeyName(std::int32_t code)
{
    static const std::map<std::int32_t, const char*> names{
        { 0x01, "Escape" }, { 0x02, "1" }, { 0x03, "2" }, { 0x04, "3" }, { 0x05, "4" }, { 0x06, "5" }, { 0x07, "6" },
        { 0x08, "7" }, { 0x09, "8" }, { 0x0A, "9" }, { 0x0B, "0" }, { 0x0C, "-" }, { 0x0D, "=" }, { 0x0E, "Backspace" },
        { 0x0F, "Tab" }, { 0x10, "Q" }, { 0x11, "W" }, { 0x12, "E" }, { 0x13, "R" }, { 0x14, "T" }, { 0x15, "Y" },
        { 0x16, "U" }, { 0x17, "I" }, { 0x18, "O" }, { 0x19, "P" }, { 0x1A, "[" }, { 0x1B, "]" }, { 0x1C, "Enter" },
        { 0x1D, "Left Ctrl" }, { 0x1E, "A" }, { 0x1F, "S" }, { 0x20, "D" }, { 0x21, "F" }, { 0x22, "G" }, { 0x23, "H" },
        { 0x24, "J" }, { 0x25, "K" }, { 0x26, "L" }, { 0x27, ";" }, { 0x28, "'" }, { 0x29, "~" }, { 0x2A, "Left Shift" },
        { 0x2B, "\\" }, { 0x2C, "Z" }, { 0x2D, "X" }, { 0x2E, "C" }, { 0x2F, "V" }, { 0x30, "B" }, { 0x31, "N" },
        { 0x32, "M" }, { 0x33, "," }, { 0x34, "." }, { 0x35, "/" }, { 0x36, "Right Shift" }, { 0x37, "NUM*" },
        { 0x38, "Left Alt" }, { 0x39, "Space" }, { 0x3A, "Caps Lock" }, { 0x3B, "F1" }, { 0x3C, "F2" }, { 0x3D, "F3" },
        { 0x3E, "F4" }, { 0x3F, "F5" }, { 0x40, "F6" }, { 0x41, "F7" }, { 0x42, "F8" }, { 0x43, "F9" }, { 0x44, "F10" },
        { 0x45, "Num Lock" }, { 0x46, "Scroll Lock" }, { 0x47, "NUM7" }, { 0x48, "NUM8" }, { 0x49, "NUM9" },
        { 0x4A, "NUM-" }, { 0x4B, "NUM4" }, { 0x4C, "NUM5" }, { 0x4D, "NUM6" }, { 0x4E, "NUM+" }, { 0x4F, "NUM1" },
        { 0x50, "NUM2" }, { 0x51, "NUM3" }, { 0x52, "NUM0" }, { 0x53, "NUM." }, { 0x57, "F11" }, { 0x58, "F12" },
        { 0x9C, "NUM Enter" }, { 0x9D, "Right Ctrl" }, { 0xB5, "NUM/" }, { 0xB8, "Right Alt" }, { 0xC5, "Pause" },
        { 0xC7, "Home" }, { 0xC8, "Up Arrow" }, { 0xC9, "PgUp" }, { 0xCB, "Left Arrow" }, { 0xCD, "Right Arrow" },
        { 0xCF, "End" }, { 0xD0, "Down Arrow" }, { 0xD1, "PgDown" }, { 0xD2, "Insert" }, { 0xD3, "Delete" },
        { 0x100, "Left Mouse Button" }, { 0x101, "Right Mouse Button" }, { 0x102, "Middle Mouse Button" },
        { 0x103, "Mouse Button 3" }, { 0x104, "Mouse Button 4" }, { 0x105, "Mouse Button 5" },
        { 0x106, "Mouse Button 6" }, { 0x107, "Mouse Button 7" }, { 0x108, "Mouse Wheel Up" },
        { 0x109, "Mouse Wheel Down" },
    };
    const auto it = names.find(code);
    return it == names.end() ? std::string() : it->second;
}

// ---------------------------------------------------------------------------------------------------------
// Format strings (sv_Construct, MessageEx, PrintToConsole ...). Specifiers: %% %z %r %e %a %n %i %c %k %v
// %p{o,s,p} %q %{ %} %x/%X (optional one-digit width) and printf numeric specs (%g %.2f %5.0f %d ...).
// ---------------------------------------------------------------------------------------------------------

struct FormRef
{
    std::uint32_t id{ 0 };
    auto operator<=>(const FormRef&) const = default;
};

using FormatArg = std::variant<std::monostate, double, std::string, FormRef>;

struct FormatHooks
{
    std::function<std::string(std::uint32_t)> name;  // %n, %v
    std::function<std::int32_t(std::uint32_t)> sex;  // %p: -1 not an actor, 0 male, 1 female
};

inline double ArgNumber(const FormatArg& a)
{
    if (const auto* d = std::get_if<double>(&a)) return *d;
    if (const auto* f = std::get_if<FormRef>(&a)) return static_cast<double>(f->id);
    if (const auto* s = std::get_if<std::string>(&a)) return std::strtod(s->c_str(), nullptr);
    return 0.0;
}

inline std::uint32_t ArgForm(const FormatArg& a)
{
    if (const auto* f = std::get_if<FormRef>(&a)) return f->id;
    if (const auto* d = std::get_if<double>(&a)) return static_cast<std::uint32_t>(*d);
    return 0;
}

inline std::string ArgString(const FormatArg& a)
{
    if (const auto* s = std::get_if<std::string>(&a)) return *s;
    if (const auto* d = std::get_if<double>(&a)) {
        char buffer[64]{};
        std::snprintf(buffer, sizeof(buffer), "%g", *d);
        return buffer;
    }
    return {};
}

inline std::string Format(std::string_view fmt, std::span<const FormatArg> args, const FormatHooks& hooks = {})
{
    std::string out;
    std::size_t argIdx = 0;
    const auto next = [&]() -> FormatArg { return argIdx < args.size() ? args[argIdx++] : FormatArg{}; };
    const auto name = [&](std::uint32_t id) { return hooks.name && id ? hooks.name(id) : std::string(); };
    // Number of arguments a skipped specifier consumes (inside a %{ %} block whose flag is 0).
    const auto argsFor = [](char c) -> std::size_t {
        switch (Lower(c)) {
        case '%': case 'q': case 'r': case 'e': case '{': case '}': return 0;
        case 'c': return 2;
        default: return 1;
        }
    };

    for (std::size_t i = 0; i < fmt.size(); ++i) {
        const char c = fmt[i];
        if (c != '%' || i + 1 >= fmt.size()) {
            out += c;
            continue;
        }
        const char spec = fmt[++i];
        switch (Lower(spec)) {
        case '%': out += '%'; break;
        case 'z': out += ArgString(next()); break;
        case 'r': out += '\n'; break;
        case 'e': break;
        case 'q': out += '"'; break;
        case '}': break;
        case 'a': out += static_cast<char>(static_cast<int>(ArgNumber(next()))); break;
        case 'n': out += name(ArgForm(next())); break;
        case 'v': {
            const auto a = next();
            out += std::holds_alternative<FormRef>(a) ? name(ArgForm(a)) : ArgString(a);
            break;
        }
        case 'i': out += NumToHex(ArgForm(next()), 8, false); break;
        case 'k': out += KeyName(static_cast<std::int32_t>(ArgNumber(next()))); break;
        case 'c': out += name(ArgForm(next())); next(); break;  // shortcut: component index ignored, prints the object's name
        case 'p': {
            const auto id = ArgForm(next());
            const auto sex = hooks.sex && id ? hooks.sex(id) : -1;
            const char form = i + 1 < fmt.size() ? Lower(fmt[++i]) : 's';
            static constexpr std::array<std::array<const char*, 3>, 3> words{ { { "it", "him", "her" }, { "it", "he", "she" }, { "its", "his", "her" } } };
            const int row = form == 'o' ? 0 : (form == 'p' ? 2 : 1);
            out += words[row][sex < 0 ? 0 : sex + 1];
            break;
        }
        case '{': {
            const auto close = fmt.find("%}", i + 1);
            if (close == std::string_view::npos) break;
            if (ArgNumber(next()) == 0.0) {
                for (std::size_t j = i + 1; j < close; ++j) {
                    if (fmt[j] == '%' && j + 1 < close) argIdx += argsFor(fmt[++j]);
                }
                i = close + 1;
            }
            break;
        }
        case 'x': {
            int width = 0;
            if (i + 1 < fmt.size() && std::isdigit(static_cast<unsigned char>(fmt[i + 1]))) width = fmt[++i] - '0';
            char buffer[32]{};
            std::snprintf(buffer, sizeof(buffer), spec == 'x' ? "%0*llx" : "%0*llX", width,
                          static_cast<unsigned long long>(static_cast<long long>(ArgNumber(next()))));
            out += buffer;
            break;
        }
        default: {
            // printf numeric spec: flags/width/precision then the conversion letter.
            std::size_t j = i;
            while (j < fmt.size() && std::strchr("-+ #0123456789.", fmt[j])) ++j;
            if (j >= fmt.size()) {
                out.append(fmt.substr(i - 1));
                i = fmt.size();
                break;
            }
            const char conv = fmt[j];
            std::string spec_text = "%" + std::string(fmt.substr(i, j - i + 1));
            char buffer[512]{};
            const double value = ArgNumber(next());
            if (std::strchr("diuoc", conv)) {
                spec_text.insert(spec_text.size() - 1, "ll");
                std::snprintf(buffer, sizeof(buffer), spec_text.c_str(), static_cast<long long>(value));
            } else if (std::strchr("fFeEgGaA", conv)) {
                std::snprintf(buffer, sizeof(buffer), spec_text.c_str(), value);
            } else {
                --argIdx;
                out.append(spec_text);
                i = j;
                break;
            }
            out += buffer;
            i = j;
            break;
        }
        }
    }
    return out;
}

// ---------------------------------------------------------------------------------------------------------
// Math
// ---------------------------------------------------------------------------------------------------------

inline constexpr double kDegToRad = 3.14159265358979323846 / 180.0;

inline double Fmod(double x, double n, double offset)
{
    if (n == 0.0) {
        return 0.0;
    }

    const auto signedLikeN = [n](double value) {
        const double remainder = std::fmod(value, n);
        return remainder != 0.0 && (remainder < 0.0) != (n < 0.0) ? remainder + n : remainder;
    };

    const double offsetRemainder = signedLikeN(offset);
    const double result = signedLikeN(x) + (offset - offsetRemainder);

    // Compared with the offset's remainder, not the offset itself: scripts rely on the results this gives outside 0..n.
    const bool outside = n > 0.0 ? result < offsetRemainder : result > offsetRemainder;
    return outside ? result + n : result;
}

inline std::int32_t SetBit(std::int32_t value, std::int32_t bit, bool set)
{
    const auto mask = 1u << (static_cast<std::uint32_t>(bit) & 31);
    const auto v = static_cast<std::uint32_t>(value);
    return static_cast<std::int32_t>(set ? (v | mask) : (v & ~mask));
}

inline std::int32_t GetBit(std::int32_t value, std::int32_t bit)
{
    return static_cast<std::int32_t>((static_cast<std::uint32_t>(value) >> (static_cast<std::uint32_t>(bit) & 31)) & 1);
}

// Vectors and quaternions (w, x, y, z), angles in degrees. Adapted from Algohol, Copyright (c) 2007 by entim, MIT License
// (THIRD_PARTY.md).
using Vec3 = std::array<float, 3>;
using Quat = std::array<float, 4>;

inline Vec3 V3Normalize(Vec3 v)
{
    const float len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    const float inv = len > 0 ? 1.0f / len : 0.0f;
    return { v[0] * inv, v[1] * inv, v[2] * inv };
}

// Algohol's cross product order: b x a.
inline Vec3 V3Cross(Vec3 a, Vec3 b)
{
    return { b[1] * a[2] - b[2] * a[1], b[2] * a[0] - b[0] * a[2], b[0] * a[1] - b[1] * a[0] };
}

inline Quat QNormalize(Quat q)
{
    const float len = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    const float inv = len > 0 ? 1.0f / len : 0.0f;
    return { q[0] * inv, q[1] * inv, q[2] * inv, q[3] * inv };
}

inline Quat QMul(Quat a, Quat b)
{
    return { a[0] * b[0] - a[1] * b[1] - a[2] * b[2] - a[3] * b[3], a[0] * b[1] + a[1] * b[0] - a[2] * b[3] + a[3] * b[2],
             a[0] * b[2] + a[1] * b[3] + a[2] * b[0] - a[3] * b[1], a[0] * b[3] - a[1] * b[2] + a[2] * b[1] + a[3] * b[0] };
}

// Rotates v the way Algohol's QMultQuatVector3 does: 90 degrees about +Z takes +X to -Y.
inline Vec3 QRotate(Quat q, Vec3 v)
{
    const Quat c{ q[0], -q[1], -q[2], -q[3] };
    const auto r = QMul(QMul(q, { 0, v[0], v[1], v[2] }), c);
    return { r[1], r[2], r[3] };
}

inline Quat QFromAxisAngle(Vec3 axis, float degrees)
{
    const auto a = V3Normalize(axis);
    const float half = static_cast<float>(degrees * kDegToRad / 2);
    const float s = std::sin(half);
    return { std::cos(half), a[0] * s, a[1] * s, a[2] * s };
}

// elevation (X), bank (Y), heading (Z); actorFlag ignores bank (actors only pitch and turn).
inline Quat QFromEuler(float elevation, float bank, float heading, bool actorFlag)
{
    const float h1 = static_cast<float>(elevation * kDegToRad / 2), h3 = static_cast<float>(heading * kDegToRad / 2);
    const float c1 = std::cos(h1), s1 = std::sin(h1), c3 = std::cos(h3), s3 = std::sin(h3);
    if (actorFlag) return { c1 * c3, s1 * c3, -s1 * s3, c1 * s3 };
    const float h2 = static_cast<float>(bank * kDegToRad / 2);
    const float c2 = std::cos(h2), s2 = std::sin(h2);
    return { c1 * c2 * c3 + s1 * s2 * s3, s1 * c2 * c3 - c1 * s2 * s3, c1 * s2 * c3 + s1 * c2 * s3, c1 * c2 * s3 - s1 * s2 * c3 };
}

// QToEuler (legacy=true) and QToEulerEx (legacy=false) differ only at the gimbal poles.
inline Vec3 QToEuler(Quat q, bool actorFlag, bool legacy)
{
    constexpr float r2d = static_cast<float>(1.0 / kDegToRad);
    const float w = q[0], x = q[1], y = q[2], z = q[3];
    const float sw = w * w, sx = x * x, sy = y * y, sz = z * z;
    if (actorFlag) {
        return { -std::asin(2 * y * z - 2 * w * x) * r2d, 0.0f, -std::atan2(2 * x * y - 2 * w * z, sw + sx - sy - sz) * r2d };
    }
    const float unit = sw + sx + sy + sz;
    const float test = x * z - w * y;
    const float pole = (legacy ? 0.49992f : 0.4999999f) * unit;
    if (test > pole || test < -pole) {
        const float bank = test > 0 ? -90.0f : 90.0f;
        if (!legacy) return { 0.0f, bank, 2 * std::atan2(z, w) * r2d };
        const float sign = test > 0 ? 1.0f : -1.0f;
        return { -std::atan2(sign * (2 * x * y - 2 * w * z), sw - sx + sy - sz) * r2d, bank, 0.0f };
    }
    return { -std::atan2(-2 * x * w - 2 * y * z, sw - sx - sy + sz) * r2d, -std::asin(2 * test / unit) * r2d,
             -std::atan2(-2 * x * y - 2 * w * z, sw + sx - sy - sz) * r2d };
}

inline Quat QInterpolate(Quat a, Quat b, float t, bool slerp)
{
    if (slerp) {
        a = QNormalize(a);
        b = QNormalize(b);
    }
    float cosHalf = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
    if (slerp && std::fabs(cosHalf) >= 1.0f) return a;
    if (cosHalf < 0) {
        for (auto& v : a) v = -v;
        cosHalf = -cosHalf;
    }
    Quat out{};
    if (!slerp) {
        for (int i = 0; i < 4; ++i) out[i] = a[i] + (b[i] - a[i]) * t;
        return QNormalize(out);
    }
    const float halfTheta = std::acos(cosHalf);
    const float sinHalf = std::sqrt(1.0f - cosHalf * cosHalf);
    if (std::fabs(sinHalf) < 0.001f) {
        for (int i = 0; i < 4; ++i) out[i] = a[i] * 0.5f + b[i] * 0.5f;
        return out;
    }
    const float ra = std::sin((1 - t) * halfTheta) / sinHalf, rb = std::sin(t * halfTheta) / sinHalf;
    for (int i = 0; i < 4; ++i) out[i] = a[i] * ra + b[i] * rb;
    return out;
}

// ---------------------------------------------------------------------------------------------------------
// NVSE arrays: Array (packed, keys 0..n-1), Map (numeric keys) and StringMap (case-insensitive string keys).
// Elements are numbers, strings, forms (by FormID) or other arrays. Arrays are shared by handle (Int > 0).
// Lifetime: refs counts handles held by persistent variables (ar_Assign) and by elements of other arrays;
// Collect() drops unreferenced arrays that were not touched since the previous Collect (run at each save).
// ---------------------------------------------------------------------------------------------------------

using ArrayID = std::int32_t;

struct ArrayRef
{
    ArrayID id{ 0 };
    auto operator<=>(const ArrayRef&) const = default;
};

using Element = std::variant<std::monostate, double, std::string, FormRef, ArrayRef>;
using Key = std::variant<double, std::string>;

enum class ArrayKind : std::uint8_t { kArray, kMap, kStringMap };

inline constexpr double kBadNumericIndex = -99999.0;

struct KeyLess
{
    bool operator()(const Key& a, const Key& b) const
    {
        if (a.index() != b.index()) return a.index() < b.index();
        if (a.index() == 0) return std::get<0>(a) < std::get<0>(b);
        return CompareNoCase(std::get<1>(a), std::get<1>(b)) < 0;
    }
};

// Strings compare case-insensitively, as NVSE array elements do.
inline bool ElementEquals(const Element& a, const Element& b)
{
    if (a.index() != b.index()) return false;
    if (const auto* s = std::get_if<std::string>(&a)) return CompareNoCase(*s, std::get<std::string>(b)) == 0;
    return a == b;
}

struct Array
{
    ArrayKind kind{ ArrayKind::kArray };
    std::map<Key, Element, KeyLess> items;
    std::int32_t refs{ 0 };
    bool touched{ true };
};

class ArrayStore
{
public:
    ArrayID Create(ArrayKind a_kind)
    {
        while (!next_ || arrays_.contains(next_)) next_ = next_ < 0x7FFFFFFF ? next_ + 1 : 1;
        const auto id = next_++;
        arrays_[id].kind = a_kind;
        return id;
    }

    Array* Get(ArrayID a_id)
    {
        const auto it = arrays_.find(a_id);
        if (it == arrays_.end()) return nullptr;
        it->second.touched = true;
        return &it->second;
    }

    std::size_t Count() const { return arrays_.size(); }

    std::int32_t Size(ArrayID a_id)
    {
        const auto* a = Get(a_id);
        return a ? static_cast<std::int32_t>(a->items.size()) : -1;
    }

    // Key accepted by this array's kind: packed arrays take whole numbers, StringMaps take strings.
    static bool KeyFits(const Array& a, const Key& k)
    {
        if (a.kind == ArrayKind::kStringMap) return std::holds_alternative<std::string>(k);
        if (!std::holds_alternative<double>(k)) return false;
        return a.kind != ArrayKind::kArray || std::get<double>(k) == std::floor(std::get<double>(k));
    }

    bool Set(ArrayID a_id, const Key& a_key, Element a_value)
    {
        auto* a = Get(a_id);
        if (!a || !KeyFits(*a, a_key)) return false;
        if (a->kind == ArrayKind::kArray) {
            const double i = std::get<double>(a_key);
            if (i < 0 || i > static_cast<double>(a->items.size())) return false;  // packed: overwrite or append only
        }
        Retain(a_value);
        auto& slot = a->items[a_key];
        Release(slot);
        slot = std::move(a_value);
        return true;
    }

    const Element* At(ArrayID a_id, const Key& a_key)
    {
        auto* a = Get(a_id);
        if (!a) return nullptr;
        const auto it = a->items.find(a_key);
        return it == a->items.end() ? nullptr : &it->second;
    }

    bool HasKey(ArrayID a_id, const Key& a_key) { return At(a_id, a_key) != nullptr; }

    // Erases all (no key), one key, or the inclusive range [lo, hi]. Packed arrays are re-keyed. Returns the count.
    std::int32_t Erase(ArrayID a_id, const std::optional<Key>& a_lo, const std::optional<Key>& a_hi)
    {
        auto* a = Get(a_id);
        if (!a) return -1;
        std::int32_t n = 0;
        for (auto it = a->items.begin(); it != a->items.end();) {
            const bool all = !a_lo;
            const bool hit = all || (a_hi ? !KeyLess{}(it->first, *a_lo) && !KeyLess{}(*a_hi, it->first)
                                          : !KeyLess{}(it->first, *a_lo) && !KeyLess{}(*a_lo, it->first));
            if (hit) {
                Release(it->second);
                it = a->items.erase(it);
                ++n;
            } else {
                ++it;
            }
        }
        if (a->kind == ArrayKind::kArray) Repack(*a);
        return n;
    }

    bool Insert(ArrayID a_id, std::int32_t a_index, Element a_value)
    {
        auto* a = Get(a_id);
        if (!a || a->kind != ArrayKind::kArray || a_index < 0 || a_index > static_cast<std::int32_t>(a->items.size())) return false;
        auto values = Values(*a);
        Retain(a_value);
        values.insert(values.begin() + a_index, std::move(a_value));
        Assign(*a, std::move(values));
        return true;
    }

    bool InsertRange(ArrayID a_id, std::int32_t a_index, ArrayID a_range)
    {
        auto* src = Get(a_range);
        auto* a = Get(a_id);
        if (!a || !src || a->kind != ArrayKind::kArray || a_index < 0 || a_index > static_cast<std::int32_t>(a->items.size())) return false;
        auto values = Values(*a);
        auto extra = Values(*src);
        for (const auto& e : extra) Retain(e);
        values.insert(values.begin() + a_index, extra.begin(), extra.end());
        Assign(*a, std::move(values));
        return true;
    }

    bool Append(ArrayID a_id, Element a_value)
    {
        auto* a = Get(a_id);
        if (!a || a->kind != ArrayKind::kArray) return false;
        return Set(a_id, static_cast<double>(a->items.size()), std::move(a_value));
    }

    bool Resize(ArrayID a_id, std::int32_t a_size, const Element& a_pad)
    {
        auto* a = Get(a_id);
        if (!a || a->kind != ArrayKind::kArray || a_size < 0) return false;
        auto values = Values(*a);
        while (static_cast<std::int32_t>(values.size()) > a_size) {
            Release(values.back());
            values.pop_back();
        }
        while (static_cast<std::int32_t>(values.size()) < a_size) {
            Retain(a_pad);
            values.push_back(a_pad);
        }
        Assign(*a, std::move(values));
        return true;
    }

    ArrayID FromValues(std::vector<Element> a_values)
    {
        const auto id = Create(ArrayKind::kArray);
        for (auto& v : a_values) Append(id, std::move(v));
        return id;
    }

    ArrayID Keys(ArrayID a_id)
    {
        auto* a = Get(a_id);
        if (!a) return 0;
        std::vector<Element> keys;
        for (const auto& [k, v] : a->items) {
            keys.push_back(std::holds_alternative<double>(k) ? Element{ std::get<double>(k) } : Element{ std::get<std::string>(k) });
        }
        return FromValues(std::move(keys));
    }

    ArrayID Copy(ArrayID a_id, bool a_deep)
    {
        std::map<ArrayID, ArrayID> copies;
        return Copy(a_id, a_deep, copies);
    }

    // a_copies maps each source array already copied to its copy: a shared child is copied once, and a script-built
    // cycle closes on its copy instead of recursing until the stack overflows.
    ArrayID Copy(ArrayID a_id, bool a_deep, std::map<ArrayID, ArrayID>& a_copies)
    {
        auto* a = Get(a_id);
        if (!a) return 0;
        const auto kind = a->kind;
        const auto items = a->items;
        const auto id = Create(kind);
        a_copies.emplace(a_id, id);
        for (auto [k, v] : items) {
            if (a_deep) {
                if (const auto* child = std::get_if<ArrayRef>(&v)) {
                    const auto done = a_copies.find(child->id);
                    v = ArrayRef{ done != a_copies.end() ? done->second : Copy(child->id, true, a_copies) };
                }
            }
            Set(id, k, std::move(v));
        }
        return id;
    }

    // ar_Sort: values of one type (numbers, strings, forms by FormID); mixed types give an empty array.
    // ar_SortAlpha passes a_alpha to order every value by its text (forms by a_name).
    ArrayID Sort(ArrayID a_id, bool a_descending, bool a_alpha, const std::function<std::string(std::uint32_t)>& a_name = {})
    {
        auto* a = Get(a_id);
        if (!a) return 0;
        auto values = Values(*a);
        const auto text = [&](const Element& e) -> std::string {
            if (const auto* f = std::get_if<FormRef>(&e)) return a_name ? a_name(f->id) : NumToHex(f->id, 8, false);
            return ArgString(std::holds_alternative<double>(e) ? FormatArg{ std::get<double>(e) }
                                                               : (std::holds_alternative<std::string>(e) ? FormatArg{ std::get<std::string>(e) } : FormatArg{}));
        };
        if (!a_alpha) {
            if (!values.empty() && std::ranges::any_of(values, [&](const Element& e) { return e.index() != values.front().index(); })) {
                values.clear();
            }
            if (!values.empty() && (std::holds_alternative<ArrayRef>(values.front()) || std::holds_alternative<std::monostate>(values.front()))) {
                values.clear();
            }
            std::ranges::stable_sort(values, [&](const Element& l, const Element& r) {
                if (const auto* s = std::get_if<std::string>(&l)) return CompareNoCase(*s, std::get<std::string>(r)) < 0;
                return l < r;
            });
        } else {
            std::ranges::stable_sort(values, [&](const Element& l, const Element& r) { return CompareNoCase(text(l), text(r)) < 0; });
        }
        if (a_descending) std::ranges::reverse(values);
        return FromValues(std::move(values));
    }

    // ar_Find: key of the first element equal to a_value, inside [lo, hi] for packed arrays.
    std::optional<Key> Find(ArrayID a_id, const Element& a_value, const std::optional<Key>& a_lo = {}, const std::optional<Key>& a_hi = {})
    {
        auto* a = Get(a_id);
        if (!a) return std::nullopt;
        for (const auto& [k, v] : a->items) {
            if (a_lo && KeyLess{}(k, *a_lo)) continue;
            if (a_hi && KeyLess{}(*a_hi, k)) break;
            if (ElementEquals(v, a_value)) return k;
        }
        return std::nullopt;
    }

    std::optional<Key> First(ArrayID a_id)
    {
        auto* a = Get(a_id);
        if (!a || a->items.empty()) return std::nullopt;
        return a->items.begin()->first;
    }

    std::optional<Key> Last(ArrayID a_id)
    {
        auto* a = Get(a_id);
        if (!a || a->items.empty()) return std::nullopt;
        return a->items.rbegin()->first;
    }

    std::optional<Key> Next(ArrayID a_id, const Key& a_key)
    {
        auto* a = Get(a_id);
        if (!a) return std::nullopt;
        const auto it = a->items.upper_bound(a_key);
        if (it == a->items.end()) return std::nullopt;
        return it->first;
    }

    std::optional<Key> Prev(ArrayID a_id, const Key& a_key)
    {
        auto* a = Get(a_id);
        if (!a) return std::nullopt;
        auto it = a->items.lower_bound(a_key);
        if (it == a->items.begin()) return std::nullopt;
        return (--it)->first;
    }

    std::int32_t CountValue(ArrayID a_id, const Element& a_value)
    {
        auto* a = Get(a_id);
        if (!a) return 0;
        return static_cast<std::int32_t>(std::ranges::count_if(a->items, [&](const auto& kv) { return ElementEquals(kv.second, a_value); }));
    }

    ArrayID Unique(ArrayID a_id)
    {
        auto* a = Get(a_id);
        if (!a) return 0;
        std::vector<Element> out;
        for (const auto& v : Values(*a)) {
            if (std::ranges::none_of(out, [&](const Element& e) { return ElementEquals(e, v); })) out.push_back(v);
        }
        return FromValues(std::move(out));
    }

    bool DeepEquals(ArrayID a_lhs, ArrayID a_rhs)
    {
        std::set<std::pair<ArrayID, ArrayID>> comparing;
        return DeepEquals(a_lhs, a_rhs, comparing);
    }

    // A pair already being compared further up is taken as equal, so two cyclic arrays compare without endless recursion.
    bool DeepEquals(ArrayID a_lhs, ArrayID a_rhs, std::set<std::pair<ArrayID, ArrayID>>& a_comparing)
    {
        if (!a_comparing.emplace(a_lhs, a_rhs).second) return true;
        auto* l = Get(a_lhs);
        auto* r = Get(a_rhs);
        if (!l || !r) return l == r;
        if (l->kind != r->kind || l->items.size() != r->items.size()) return false;
        auto li = l->items.begin();
        auto ri = r->items.begin();
        for (; li != l->items.end(); ++li, ++ri) {
            if (KeyLess{}(li->first, ri->first) || KeyLess{}(ri->first, li->first)) return false;
            const auto* la = std::get_if<ArrayRef>(&li->second);
            const auto* ra = std::get_if<ArrayRef>(&ri->second);
            if (la && ra) {
                if (la->id != ra->id && !DeepEquals(la->id, ra->id, a_comparing)) return false;
            } else if (!ElementEquals(li->second, ri->second)) {
                return false;
            }
        }
        return true;
    }

    // ar_Cat: appends b to a (packed) or merges b's keys into a (maps; existing keys kept unless a_overwrite).
    bool Cat(ArrayID a_id, ArrayID a_other, bool a_overwrite)
    {
        auto* a = Get(a_id);
        auto* b = Get(a_other);
        if (!a || !b || a->kind != b->kind) return false;
        const auto items = b->items;
        for (const auto& [k, v] : items) {
            if (a->kind == ArrayKind::kArray) {
                Append(a_id, v);
            } else if (a_overwrite || !a->items.contains(k)) {
                Set(a_id, k, v);
            }
        }
        return true;
    }

    // Persistent-variable bookkeeping: ar_Assign(old, new) releases old and retains new.
    void Retain(ArrayID a_id)
    {
        if (auto* a = Get(a_id)) ++a->refs;
    }

    void ReleaseID(ArrayID a_id)
    {
        if (auto* a = Get(a_id); a && a->refs > 0) --a->refs;
    }

    // Drops arrays nobody references that were not used since the last Collect; returns how many.
    std::size_t Collect()
    {
        std::size_t dropped = 0;
        bool again = true;
        while (again) {
            again = false;
            for (auto it = arrays_.begin(); it != arrays_.end();) {
                if (it->second.refs <= 0 && !it->second.touched) {
                    for (const auto& [k, v] : it->second.items) {
                        if (const auto* child = std::get_if<ArrayRef>(&v)) {
                            if (const auto c = arrays_.find(child->id); c != arrays_.end() && c->second.refs > 0) {
                                --c->second.refs;
                                again = true;
                            }
                        }
                    }
                    it = arrays_.erase(it);
                    ++dropped;
                } else {
                    ++it;
                }
            }
        }
        for (auto& [id, a] : arrays_) a.touched = false;
        return dropped;
    }

    void Clear()
    {
        arrays_.clear();
        next_ = 1;
    }

    // Binary layout (no versioning before release): u32 count, then per array: i32 id, u8 kind, i32 refs,
    // u32 items, per item: key (u8 tag, f64 | str) and element (u8 tag, f64 | str | u32 form | i32 array).
    std::string Serialize() const
    {
        std::string out;
        const auto put = [&](const auto& v) { out.append(reinterpret_cast<const char*>(&v), sizeof(v)); };
        const auto putStr = [&](const std::string& s) {
            put(static_cast<std::uint32_t>(s.size()));
            out += s;
        };
        put(static_cast<std::uint32_t>(arrays_.size()));
        for (const auto& [id, a] : arrays_) {
            put(id);
            put(static_cast<std::uint8_t>(a.kind));
            put(a.refs);
            put(static_cast<std::uint32_t>(a.items.size()));
            for (const auto& [k, v] : a.items) {
                put(static_cast<std::uint8_t>(k.index()));
                if (k.index() == 0) put(std::get<double>(k)); else putStr(std::get<std::string>(k));
                put(static_cast<std::uint8_t>(v.index()));
                switch (v.index()) {
                case 1: put(std::get<double>(v)); break;
                case 2: putStr(std::get<std::string>(v)); break;
                case 3: put(std::get<FormRef>(v).id); break;
                case 4: put(std::get<ArrayRef>(v).id); break;
                default: break;
                }
            }
        }
        return out;
    }

    // a_resolve maps a saved FormID to the current one (0 when the plugin is gone). Returns false on bad data.
    bool Deserialize(std::string_view a_data, const std::function<std::uint32_t(std::uint32_t)>& a_resolve)
    {
        Clear();
        std::size_t pos = 0;
        const auto get = [&](auto& v) {
            if (pos + sizeof(v) > a_data.size()) return false;
            std::memcpy(&v, a_data.data() + pos, sizeof(v));
            pos += sizeof(v);
            return true;
        };
        const auto getStr = [&](std::string& s) {
            std::uint32_t n = 0;
            if (!get(n) || pos + n > a_data.size()) return false;
            s.assign(a_data.data() + pos, n);
            pos += n;
            return true;
        };
        std::uint32_t count = 0;
        if (!get(count)) return a_data.empty();
        for (std::uint32_t i = 0; i < count; ++i) {
            ArrayID id = 0;
            std::uint8_t kind = 0;
            std::int32_t refs = 0;
            std::uint32_t items = 0;
            if (!get(id) || !get(kind) || !get(refs) || !get(items) || kind > 2) return false;
            auto& a = arrays_[id];
            a.kind = static_cast<ArrayKind>(kind);
            a.refs = refs;
            for (std::uint32_t j = 0; j < items; ++j) {
                std::uint8_t tag = 0;
                Key k;
                if (!get(tag)) return false;
                if (tag == 0) {
                    double d = 0;
                    if (!get(d)) return false;
                    k = d;
                } else {
                    std::string s;
                    if (!getStr(s)) return false;
                    k = std::move(s);
                }
                Element v;
                if (!get(tag)) return false;
                switch (tag) {
                case 0: break;
                case 1: { double d = 0; if (!get(d)) return false; v = d; break; }
                case 2: { std::string s; if (!getStr(s)) return false; v = std::move(s); break; }
                case 3: { std::uint32_t f = 0; if (!get(f)) return false; v = FormRef{ a_resolve ? a_resolve(f) : f }; break; }
                case 4: { ArrayID c = 0; if (!get(c)) return false; v = ArrayRef{ c }; break; }
                default: return false;
                }
                a.items[k] = std::move(v);
            }
            next_ = std::max(next_, id + 1);
        }
        return true;
    }

private:
    static std::vector<Element> Values(const Array& a)
    {
        std::vector<Element> out;
        out.reserve(a.items.size());
        for (const auto& [k, v] : a.items) out.push_back(v);
        return out;
    }

    // Replaces a packed array's contents (refcounts already adjusted by the caller).
    static void Assign(Array& a, std::vector<Element> values)
    {
        a.items.clear();
        double i = 0;
        for (auto& v : values) a.items.emplace(i++, std::move(v));
    }

    static void Repack(Array& a) { Assign(a, Values(a)); }

    void Retain(const Element& e)
    {
        if (const auto* r = std::get_if<ArrayRef>(&e)) Retain(r->id);
    }

    void Release(const Element& e)
    {
        if (const auto* r = std::get_if<ArrayRef>(&e)) ReleaseID(r->id);
    }

    std::map<ArrayID, Array> arrays_;
    ArrayID next_{ 1 };
};

// NVSE TypeOf names for an element.
inline const char* TypeName(const Element& e, ArrayStore& store)
{
    switch (e.index()) {
    case 1: return "Number";
    case 2: return "String";
    case 3: return "Form";
    case 4: {
        const auto* a = store.Get(std::get<ArrayRef>(e).id);
        if (!a) return "Array";
        return a->kind == ArrayKind::kArray ? "Array" : (a->kind == ArrayKind::kMap ? "Map" : "StringMap");
    }
    default: return "";
    }
}

inline std::optional<ArrayKind> KindFromName(std::string_view name)
{
    const auto n = ToLowerCopy(name);
    if (n.empty() || n == "array") return ArrayKind::kArray;
    if (n == "map") return ArrayKind::kMap;
    if (n == "stringmap") return ArrayKind::kStringMap;
    return std::nullopt;
}

// FNV's barter price settings: 0 fBarterBuyBase, 1 fBarterSellBase, -1 any other. Fallout 4 has neither, so a script's
// value becomes a price scale (value / FNV's default) that Fusion HUD applies to the engine's barter price.
inline int BarterSettingSide(std::string_view name)
{
    const auto n = ToLowerCopy(name);
    return n == "fbarterbuybase" ? 0 : (n == "fbartersellbase" ? 1 : -1);
}

inline constexpr float kBarterBaseDefault[2]{ 1.55F, 0.45F };  // FalloutNV.esm
}
