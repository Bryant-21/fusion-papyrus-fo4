#pragma once

// Game-free helpers behind the Fusion:JohnnyGuitar natives, so tests/ can check them on the host. Behaviour
// follows JohnnyGuitar NVSE's documented commands; the code is our own, except RgbToHsv and HsvToRgb.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "ScriptPath.h"

#include <Windows.h>
#include <bcrypt.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace fusionpapyrus::johnnyguitar::pure {

// Trust boundary for script-supplied file names: relative to the game folder, no drive, root, ':' or '..'.
inline std::optional<std::filesystem::path> SafeRelativePath(std::string_view a_path)
{
    if (a_path.empty() || a_path.size() > 260 || a_path.find(':') != std::string_view::npos) return std::nullopt;
    const auto path = ScriptPath(a_path);
    if (!path || path->has_root_name() || path->has_root_directory()) return std::nullopt;
    for (const auto& part : *path) {
        if (part == "..") return std::nullopt;
    }
    return path;
}

inline std::filesystem::path GameDirectory()
{
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    return std::filesystem::path(exe).parent_path();
}

// A script file name resolved under the game folder (where Fallout4.exe is), as JohnnyGuitar and SUP resolve them.
inline std::optional<std::filesystem::path> GameFile(std::string_view a_path)
{
    const auto relative = SafeRelativePath(a_path);
    return relative ? std::optional(GameDirectory() / *relative) : std::nullopt;
}

// Texture path as scripts pass it ("x\y.dds", "textures\x\y.dds" or "data\textures\x\y.dds") -> "textures\x\y.dds".
inline std::string TexturePath(std::string a_path)
{
    const auto starts = [&](std::string_view prefix) {
        return a_path.size() >= prefix.size() && std::equal(prefix.begin(), prefix.end(), a_path.begin(), [](char p, char c) {
            return p == std::tolower(static_cast<unsigned char>(c == '/' ? '\\' : c));
        });
    };
    if (starts("data\\")) a_path.erase(0, 5);
    if (!starts("textures\\")) a_path.insert(0, "textures\\");
    return a_path;
}

inline std::optional<std::vector<std::uint8_t>> ReadFileBytes(const std::filesystem::path& a_path, std::size_t a_maxBytes = SIZE_MAX)
{
    std::ifstream file(a_path, std::ios::binary);
    if (!file) return std::nullopt;
    std::vector<std::uint8_t> bytes;
    char buffer[64 * 1024];
    while (bytes.size() < a_maxBytes) {
        file.read(buffer, sizeof(buffer));
        if (file.gcount() <= 0) break;
        const auto n = std::min<std::size_t>(static_cast<std::size_t>(file.gcount()), a_maxBytes - bytes.size());
        bytes.insert(bytes.end(), buffer, buffer + n);
    }
    return bytes;
}

// Lower-case hex digest of a file ("" when it can't be read). a_algorithm: BCRYPT_MD5_ALGORITHM / BCRYPT_SHA1_ALGORITHM.
inline std::string HashFile(const std::filesystem::path& a_path, const wchar_t* a_algorithm)
{
    std::ifstream file(a_path, std::ios::binary);
    if (!file) return {};
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    std::string out;
    if (BCryptOpenAlgorithmProvider(&alg, a_algorithm, nullptr, 0) == 0 && BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0) == 0) {
        char buffer[64 * 1024];
        bool ok = true;
        while (ok && (file.read(buffer, sizeof(buffer)), file.gcount() > 0)) {
            ok = BCryptHashData(hash, reinterpret_cast<PUCHAR>(buffer), static_cast<ULONG>(file.gcount()), 0) == 0;
        }
        DWORD length = 0, written = 0;
        BCryptGetProperty(alg, BCRYPT_HASH_LENGTH, reinterpret_cast<PUCHAR>(&length), sizeof(length), &written, 0);
        std::vector<UCHAR> digest(length);
        if (ok && length && BCryptFinishHash(hash, digest.data(), length, 0) == 0) {
            static constexpr char hex[] = "0123456789abcdef";
            for (const auto b : digest) out += { hex[b >> 4], hex[b & 0xF] };
        }
    }
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    return out;
}

inline std::uint32_t ReadLE32(const std::vector<std::uint8_t>& a_bytes, std::size_t a_at)
{
    if (a_at + 4 > a_bytes.size()) return 0;
    return a_bytes[a_at] | (a_bytes[a_at + 1] << 8) | (a_bytes[a_at + 2] << 16) | (static_cast<std::uint32_t>(a_bytes[a_at + 3]) << 24);
}

// Uncompressed 24-bit BMP pixel at (x, y), y counted from the top row: {R, G, B}.
inline std::optional<std::array<std::int32_t, 3>> Bmp24Pixel(const std::vector<std::uint8_t>& a_bmp, std::uint32_t a_x, std::uint32_t a_y)
{
    if (a_bmp.size() < 54 || a_bmp[0] != 'B' || a_bmp[1] != 'M') return std::nullopt;
    const std::uint32_t offset = ReadLE32(a_bmp, 10);
    const auto width = static_cast<std::int32_t>(ReadLE32(a_bmp, 18));
    const auto height = static_cast<std::int32_t>(ReadLE32(a_bmp, 22));
    const std::uint16_t bpp = static_cast<std::uint16_t>(a_bmp[28] | (a_bmp[29] << 8));
    if (bpp != 24 || ReadLE32(a_bmp, 30) != 0 || width <= 0 || height == 0) return std::nullopt;
    const std::uint32_t rows = static_cast<std::uint32_t>(std::abs(height));
    if (a_x >= static_cast<std::uint32_t>(width) || a_y >= rows) return std::nullopt;
    const std::size_t stride = (static_cast<std::size_t>(width) * 3 + 3) & ~std::size_t{ 3 };
    const std::size_t row = height > 0 ? rows - 1 - a_y : a_y;  // positive height = bottom-up rows
    const std::size_t at = offset + row * stride + static_cast<std::size_t>(a_x) * 3;
    if (at + 3 > a_bmp.size()) return std::nullopt;
    return std::array<std::int32_t, 3>{ a_bmp[at + 2], a_bmp[at + 1], a_bmp[at] };
}

struct DdsInfo
{
    std::uint32_t width{ 0 };
    std::uint32_t height{ 0 };
    std::uint32_t mipMaps{ 0 };
    std::int32_t format{ 0 };  // last FourCC digit, as JohnnyGuitar reports it: DXT1 = 1, DXT5 = 5, DX10 = 0
};

inline std::optional<DdsInfo> ParseDdsHeader(const std::vector<std::uint8_t>& a_dds)
{
    if (a_dds.size() < 128 || ReadLE32(a_dds, 0) != 0x20534444) return std::nullopt;  // "DDS "
    return DdsInfo{ ReadLE32(a_dds, 16), ReadLE32(a_dds, 12), ReadLE32(a_dds, 28), static_cast<std::int32_t>(a_dds[87]) - '0' };
}

// RgbToHsv and HsvToRgb are adapted from JohnnyGuitar NVSE, LGPL-2.1 (THIRD_PARTY.md).
// r, g, b 0-255 -> {h 0-360, s 0-1, v 0-1}
inline std::array<float, 3> RgbToHsv(double a_r, double a_g, double a_b)
{
    const double r = a_r / 255, g = a_g / 255, b = a_b / 255;
    const double max = std::max({ r, g, b }), delta = max - std::min({ r, g, b });
    if (delta < 0.00001 || max <= 0.0) return { 0.0f, 0.0f, static_cast<float>(max) };
    double h = r >= max ? (g - b) / delta : g >= max ? 2.0 + (b - r) / delta : 4.0 + (r - g) / delta;
    h *= 60.0;
    if (h < 0.0) h += 360.0;
    return { static_cast<float>(h), static_cast<float>(delta / max), static_cast<float>(max) };
}

// h 0-360, s 0-1, v 0-1 -> {r, g, b} 0-255 (rounded)
inline std::array<float, 3> HsvToRgb(double a_h, double a_s, double a_v)
{
    double r = a_v, g = a_v, b = a_v;
    if (a_s > 0.0) {
        const double hh = (a_h >= 360.0 ? 0.0 : a_h) / 60.0;
        const auto sector = static_cast<long>(hh);
        const double f = hh - sector, p = a_v * (1 - a_s), q = a_v * (1 - a_s * f), t = a_v * (1 - a_s * (1 - f));
        switch (sector) {
        case 0: r = a_v, g = t, b = p; break;
        case 1: r = q, g = a_v, b = p; break;
        case 2: r = p, g = a_v, b = t; break;
        case 3: r = p, g = q, b = a_v; break;
        case 4: r = t, g = p, b = a_v; break;
        default: r = a_v, g = p, b = q; break;
        }
    }
    return { static_cast<float>(std::round(r * 255)), static_cast<float>(std::round(g * 255)), static_cast<float>(std::round(b * 255)) };
}

// JohnnyGuitar GetTimePlayed unit: 0 = milliseconds, 1 = seconds, 2 = minutes, anything else 0.
inline double TimePlayed(std::uint64_t a_elapsedMs, std::int32_t a_unit)
{
    switch (a_unit) {
    case 0: return static_cast<double>(a_elapsedMs);
    case 1: return a_elapsedMs / 1000.0;
    case 2: return a_elapsedMs / 60000.0;
    default: return 0.0;
    }
}
}
