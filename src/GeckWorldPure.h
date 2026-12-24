#pragma once

// Host-testable parts of Fusion:Geck's world natives (src/GeckWorld.cpp).
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace fusionpapyrus::geck::world::pure {
// GECK SwapTextureOnRef's "Block:Slot": "##Block" matches every shape whose name contains Block; no slot means 0.
struct SwapTarget {
    std::string_view name;
    bool partial{};
    std::uint32_t slot{};
    bool operator==(const SwapTarget&) const = default;
};

inline SwapTarget ParseSwapTarget(std::string_view a_block)
{
    SwapTarget target{ a_block };
    if (const auto colon = a_block.rfind(':'); colon != std::string_view::npos) {
        std::from_chars(a_block.data() + colon + 1, a_block.data() + a_block.size(), target.slot);
        target.name = a_block.substr(0, colon);
    }
    target.partial = target.name.starts_with("##");
    if (target.partial) target.name.remove_prefix(2);
    return target;
}

struct TextureSwap {
    std::string block;  // the script's "Block:Slot"
    std::string texture;
};

// Reference FormID -> its swaps in the order they apply.
using TextureSwaps = std::map<std::uint32_t, std::vector<TextureSwap>>;

// A new swap of the same block and slot replaces the old one; the others keep their order, so applying the list again
// leaves every shape as the scripts left it.
inline void RecordSwap(std::vector<TextureSwap>& a_swaps, TextureSwap a_swap)
{
    const auto target = ParseSwapTarget(a_swap.block);
    std::erase_if(a_swaps, [&](const TextureSwap& a_old) { return ParseSwapTarget(a_old.block) == target; });
    a_swaps.push_back(std::move(a_swap));
}

// Co-save: per swap the u32 reference, then block and texture, each a u16 length and its bytes.
inline std::vector<std::byte> EncodeTextureSwaps(const TextureSwaps& a_swaps)
{
    std::vector<std::byte> bytes;
    const auto put = [&bytes](const void* a_data, std::size_t a_size) {
        const auto* begin = static_cast<const std::byte*>(a_data);
        bytes.insert(bytes.end(), begin, begin + a_size);
    };
    const auto putString = [&put](const std::string& a_text) {
        const auto length = static_cast<std::uint16_t>(a_text.size());
        put(&length, sizeof(length));
        put(a_text.data(), length);
    };
    for (const auto& [ref, swaps] : a_swaps) {
        for (const auto& swap : swaps) {
            put(&ref, sizeof(ref));
            putString(swap.block);
            putString(swap.texture);
        }
    }
    return bytes;
}

// Calls a_add(reference, swap) per swap in saved order; false when the record is truncated.
template <class Add>
bool DecodeTextureSwaps(const std::vector<std::byte>& a_bytes, Add&& a_add)
{
    std::size_t at{};
    const auto take = [&](void* a_target, std::size_t a_size) {
        if (at + a_size > a_bytes.size()) return false;
        std::memcpy(a_target, a_bytes.data() + at, a_size);
        at += a_size;
        return true;
    };
    const auto takeString = [&](std::string& a_text) {
        std::uint16_t length{};
        if (!take(&length, sizeof(length))) return false;
        a_text.assign(length, '\0');
        return take(a_text.data(), length);
    };
    while (at < a_bytes.size()) {
        std::uint32_t ref{};
        TextureSwap swap;
        if (!take(&ref, sizeof(ref)) || !takeString(swap.block) || !takeString(swap.texture)) return false;
        a_add(ref, std::move(swap));
    }
    return true;
}
}
