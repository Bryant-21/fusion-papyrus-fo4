#pragma once

// Game-free helpers behind Fusion:Strings, so tests/ can check them on the host. Papyrus strings are narrow
// byte strings; case folding and character classes are ASCII only.
#include <algorithm>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

namespace fusionpapyrus::strings::pure {

inline char Lower(char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; }
inline char Upper(char c) { return (c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c; }
inline bool IsSpace(char c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
inline bool IsDigit(char c) { return c >= '0' && c <= '9'; }

inline bool CharEq(char a, char b, bool cs) { return cs ? a == b : Lower(a) == Lower(b); }

inline bool Equals(std::string_view a, std::string_view b, bool cs = false)
{
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [cs](char x, char y) { return CharEq(x, y, cs); });
}

inline std::string ToLower(std::string s) { std::ranges::transform(s, s.begin(), Lower); return s; }
inline std::string ToUpper(std::string s) { std::ranges::transform(s, s.begin(), Upper); return s; }

// Negative or past-the-end start clamps; an empty needle matches at start.
inline std::int32_t IndexOf(std::string_view s, std::string_view find, std::int32_t start = 0, bool cs = false)
{
    const auto from = static_cast<std::size_t>(std::clamp<std::int32_t>(start, 0, static_cast<std::int32_t>(s.size())));
    const auto it = std::search(s.begin() + from, s.end(), find.begin(), find.end(), [cs](char a, char b) { return CharEq(a, b, cs); });
    return it == s.end() && !find.empty() ? -1 : static_cast<std::int32_t>(it - s.begin());
}

// Last match beginning at or before start; start < 0 searches the whole string.
inline std::int32_t LastIndexOf(std::string_view s, std::string_view find, std::int32_t start = -1, bool cs = false)
{
    if (find.size() > s.size()) return -1;
    auto pos = static_cast<std::int32_t>(s.size() - find.size());
    if (start >= 0) pos = std::min(pos, start);
    for (; pos >= 0; --pos) {
        if (Equals(s.substr(static_cast<std::size_t>(pos), find.size()), find, cs)) return pos;
    }
    return -1;
}

inline bool Contains(std::string_view s, std::string_view find, bool cs = false) { return IndexOf(s, find, 0, cs) >= 0; }
inline bool StartsWith(std::string_view s, std::string_view p, bool cs = false) { return s.size() >= p.size() && Equals(s.substr(0, p.size()), p, cs); }
inline bool EndsWith(std::string_view s, std::string_view p, bool cs = false) { return s.size() >= p.size() && Equals(s.substr(s.size() - p.size()), p, cs); }

// len < 0 takes the rest; out-of-range parts are clipped, never an error.
inline std::string Substring(std::string_view s, std::int32_t start, std::int32_t len = -1)
{
    if (start < 0 || static_cast<std::size_t>(start) >= s.size() || len == 0) return {};
    return std::string(s.substr(static_cast<std::size_t>(start), len < 0 ? std::string_view::npos : static_cast<std::size_t>(len)));
}
inline std::string Left(std::string_view s, std::int32_t n) { return n <= 0 ? std::string{} : std::string(s.substr(0, static_cast<std::size_t>(n))); }
inline std::string Right(std::string_view s, std::int32_t n)
{
    if (n <= 0) return {};
    const auto k = std::min(s.size(), static_cast<std::size_t>(n));
    return std::string(s.substr(s.size() - k));
}

inline std::string TrimStart(std::string_view s)
{
    const auto it = std::ranges::find_if_not(s, IsSpace);
    return std::string(it, s.end());
}
inline std::string TrimEnd(std::string_view s)
{
    auto n = s.size();
    while (n > 0 && IsSpace(s[n - 1])) --n;
    return std::string(s.substr(0, n));
}
inline std::string Trim(std::string_view s) { return TrimStart(TrimEnd(s)); }

inline bool IsWhitespace(std::string_view s) { return std::ranges::all_of(s, IsSpace); }

// Empty delimiter splits into single characters. Empty fields are kept. limit > 0 caps the piece count;
// the last piece then holds the unsplit rest.
inline std::vector<std::string> Split(std::string_view s, std::string_view delim, std::int32_t limit = 0)
{
    std::vector<std::string> out;
    if (s.empty()) return out;
    if (delim.empty()) {
        for (std::size_t i = 0; i < s.size(); ++i) {
            if (limit > 0 && static_cast<std::int32_t>(out.size()) == limit - 1) {
                out.emplace_back(s.substr(i));
                return out;
            }
            out.emplace_back(1, s[i]);
        }
        return out;
    }
    std::size_t from = 0;
    for (;;) {
        const auto at = (limit > 0 && static_cast<std::int32_t>(out.size()) == limit - 1) ? std::string_view::npos : s.find(delim, from);
        if (at == std::string_view::npos) {
            out.emplace_back(s.substr(from));
            return out;
        }
        out.emplace_back(s.substr(from, at - from));
        from = at + delim.size();
    }
}

inline std::string Join(const std::vector<std::string>& parts, std::string_view delim)
{
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i) out += delim;
        out += parts[i];
    }
    return out;
}

// An empty find returns s unchanged.
inline std::string Replace(std::string_view s, std::string_view find, std::string_view repl, bool cs = false)
{
    if (find.empty()) return std::string(s);
    std::string out;
    std::size_t from = 0;
    for (std::int32_t at; (at = IndexOf(s, find, static_cast<std::int32_t>(from), cs)) >= 0;) {
        out.append(s.substr(from, static_cast<std::size_t>(at) - from)).append(repl);
        from = static_cast<std::size_t>(at) + find.size();
    }
    return out.append(s.substr(from));
}

// pad uses its first character; an empty pad means a space. Strings already at width are returned as-is.
inline std::string PadLeft(std::string_view s, std::int32_t width, std::string_view pad = " ")
{
    const auto n = static_cast<std::size_t>(std::max<std::int32_t>(width, 0));
    return n <= s.size() ? std::string(s) : std::string(n - s.size(), pad.empty() ? ' ' : pad[0]).append(s);
}
inline std::string PadRight(std::string_view s, std::int32_t width, std::string_view pad = " ")
{
    const auto n = static_cast<std::size_t>(std::max<std::int32_t>(width, 0));
    return n <= s.size() ? std::string(s) : std::string(s).append(n - s.size(), pad.empty() ? ' ' : pad[0]);
}

// shortcut: results are capped at 64 KiB so a typo'd count cannot exhaust memory; raise if a mod needs more.
inline constexpr std::size_t kMaxResult = 65536;

inline std::string Repeat(std::string_view s, std::int32_t count)
{
    std::string out;
    for (std::int32_t i = 0; i < count && out.size() + s.size() <= kMaxResult; ++i) out += s;
    return out;
}

inline std::string Reverse(std::string s) { std::ranges::reverse(s); return s; }

// Accepts optional surrounding whitespace, a sign, and a 0x prefix for hex. Out-of-range values fail.
inline bool TryInt(std::string_view text, std::int32_t& out)
{
    const auto t = Trim(text);
    std::string_view v = t;
    bool negative = false;
    if (!v.empty() && (v[0] == '-' || v[0] == '+')) {
        negative = v[0] == '-';
        v.remove_prefix(1);
    }
    int base = 10;
    if (v.size() > 2 && v[0] == '0' && (v[1] == 'x' || v[1] == 'X')) {
        base = 16;
        v.remove_prefix(2);
    }
    if (v.empty() || v[0] == '-' || v[0] == '+') return false;
    std::int64_t value = 0;
    const auto [end, ec] = std::from_chars(v.data(), v.data() + v.size(), value, base);
    if (ec != std::errc{} || end != v.data() + v.size()) return false;
    if (negative) value = -value;
    // Hex covers the full 32-bit pattern (0xFFFFFFFF = -1), as FormIDs are written.
    if (base == 16 && !negative && value <= 0xFFFFFFFFll) value = static_cast<std::int32_t>(static_cast<std::uint32_t>(value));
    if (value < INT32_MIN || value > INT32_MAX) return false;
    out = static_cast<std::int32_t>(value);
    return true;
}

inline bool TryFloat(std::string_view text, float& out)
{
    const auto t = Trim(text);
    std::string_view v = t;
    if (!v.empty() && v[0] == '+') v.remove_prefix(1);
    if (v.empty()) return false;
    const auto [end, ec] = std::from_chars(v.data(), v.data() + v.size(), out);
    return ec == std::errc{} && end == v.data() + v.size();
}

// true/false, yes/no, on/off (any case) and integers (non-zero is true).
inline bool TryBool(std::string_view text, bool& out)
{
    const auto t = Trim(text);
    for (const auto word : { "true", "yes", "on" }) {
        if (Equals(t, word)) return out = true, true;
    }
    for (const auto word : { "false", "no", "off" }) {
        if (Equals(t, word)) return out = false, true;
    }
    std::int32_t n = 0;
    if (!TryInt(t, n)) return false;
    out = n != 0;
    return true;
}

inline std::string IntToHex(std::int32_t value, std::int32_t digits = 8)
{
    char buffer[16]{};
    std::snprintf(buffer, sizeof(buffer), "%0*X", std::clamp(digits, 1, 8), static_cast<std::uint32_t>(value));
    return buffer;
}

// Optional 0x prefix; invalid text gives 0.
inline std::int32_t HexToInt(std::string_view text)
{
    auto t = Trim(text);
    std::string_view v = t;
    if (v.size() > 2 && v[0] == '0' && (v[1] == 'x' || v[1] == 'X')) v.remove_prefix(2);
    std::uint32_t value = 0;
    const auto [end, ec] = std::from_chars(v.data(), v.data() + v.size(), value, 16);
    return (v.empty() || ec != std::errc{} || end != v.data() + v.size()) ? 0 : static_cast<std::int32_t>(value);
}

// {0}..{n} take values[n]; {{ and }} are literal braces; an index out of range or a malformed token is copied as-is.
inline std::string Format(std::string_view fmt, const std::vector<std::string>& values)
{
    std::string out;
    for (std::size_t i = 0; i < fmt.size(); ++i) {
        const char c = fmt[i];
        if ((c == '{' || c == '}') && i + 1 < fmt.size() && fmt[i + 1] == c) {
            out += c;
            ++i;
            continue;
        }
        if (c == '{') {
            const auto close = fmt.find('}', i);
            std::size_t index = 0;
            const auto digits = close == std::string_view::npos ? std::string_view{} : fmt.substr(i + 1, close - i - 1);
            const auto [end, ec] = std::from_chars(digits.data(), digits.data() + digits.size(), index);
            if (!digits.empty() && ec == std::errc{} && end == digits.data() + digits.size() && index < values.size()) {
                out += values[index];
                i = close;
                continue;
            }
        }
        out += c;
    }
    return out;
}

// Byte at index (0-255), or -1 out of range.
inline std::int32_t GetCharCode(std::string_view s, std::int32_t i)
{
    return (i < 0 || static_cast<std::size_t>(i) >= s.size()) ? -1 : static_cast<unsigned char>(s[static_cast<std::size_t>(i)]);
}
inline std::string CharAt(std::string_view s, std::int32_t i) { return GetCharCode(s, i) < 0 ? std::string{} : std::string(1, s[static_cast<std::size_t>(i)]); }
// 0 and values outside 1-255 give "" (a NUL would end the VM string).
inline std::string FromCharCode(std::int32_t code) { return (code < 1 || code > 255) ? std::string{} : std::string(1, static_cast<char>(code)); }

// -1, 0, 1. natural compares digit runs by value ("item9" < "item10").
inline std::int32_t Compare(std::string_view a, std::string_view b, bool cs = false, bool natural = false)
{
    std::size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        if (natural && IsDigit(a[i]) && IsDigit(b[j])) {
            const auto si = i, sj = j;
            while (i < a.size() && a[i] == '0') ++i;
            while (j < b.size() && b[j] == '0') ++j;
            const auto di = i, dj = j;
            while (i < a.size() && IsDigit(a[i])) ++i;
            while (j < b.size() && IsDigit(b[j])) ++j;
            if (i - di != j - dj) return i - di < j - dj ? -1 : 1;
            if (const auto c = a.substr(di, i - di).compare(b.substr(dj, j - dj)); c != 0) return c < 0 ? -1 : 1;
            if (i - si != j - sj) return i - si < j - sj ? -1 : 1;  // fewer leading zeros first
            continue;
        }
        const auto x = static_cast<unsigned char>(cs ? a[i] : Lower(a[i]));
        const auto y = static_cast<unsigned char>(cs ? b[j] : Lower(b[j]));
        if (x != y) return x < y ? -1 : 1;
        ++i, ++j;
    }
    if (i == a.size() && j == b.size()) return 0;
    return i == a.size() ? -1 : 1;
}

// Greedy word wrap at whitespace; words longer than width are split. Existing newlines start new lines.
inline std::vector<std::string> Wrap(std::string_view s, std::int32_t width)
{
    std::vector<std::string> lines;
    if (width < 1) width = 1;
    const auto w = static_cast<std::size_t>(width);
    for (const auto& paragraph : Split(s, "\n")) {
        std::string line;
        std::size_t i = 0;
        const std::string_view p = paragraph;
        while (i < p.size()) {
            while (i < p.size() && IsSpace(p[i])) ++i;
            auto end = i;
            while (end < p.size() && !IsSpace(p[end])) ++end;
            auto word = p.substr(i, end - i);
            i = end;
            if (word.empty()) break;
            if (!line.empty() && line.size() + 1 + word.size() <= w) {
                line.append(" ").append(word);
                continue;
            }
            if (!line.empty()) lines.push_back(std::move(line)), line.clear();
            while (word.size() > w) {
                lines.emplace_back(word.substr(0, w));
                word.remove_prefix(w);
            }
            line = word;
        }
        lines.push_back(std::move(line));
    }
    return lines;
}
}
