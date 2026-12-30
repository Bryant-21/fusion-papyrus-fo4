#pragma once

// Game-free EditorID <-> FormID map behind the SetFormEditorID hook (EditorIdCache.cpp). Names live in one arena
// (no per-string heap node): ~12 bytes of entry + name + 16 to 32 bytes of index per form. Thread-safe: the loader may
// call Add from several threads while Papyrus looks up.
#include <algorithm>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace fusionpapyrus::edid::pure {

inline char LowerAscii(char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; }

inline int CompareNoCase(std::string_view a, std::string_view b)
{
    const auto n = std::min(a.size(), b.size());
    for (std::size_t i = 0; i < n; ++i) {
        const auto x = LowerAscii(a[i]), y = LowerAscii(b[i]);
        if (x != y) return static_cast<unsigned char>(x) < static_cast<unsigned char>(y) ? -1 : 1;
    }
    return a.size() == b.size() ? 0 : (a.size() < b.size() ? -1 : 1);
}

class Cache
{
public:
    // The game sends a reference's, cell's or topic info's EditorID again each time its record is loaded, so a name
    // the form already has must cost no memory. Another name replaces the earlier one. Empty names are ignored.
    void Add(std::uint32_t a_formID, std::string_view a_name)
    {
        if (a_name.empty() || a_name.size() > 0xFFFF) return;
        std::scoped_lock lock(m_mutex);
        if ((m_entries.size() + 1) * 2 > m_byId.size()) Grow();
        auto& slot = IdSlot(a_formID);
        if (slot && NameOf(slot - 1) == a_name) return;
        m_entries.push_back({ a_formID, static_cast<std::uint32_t>(m_arena.size()), static_cast<std::uint16_t>(a_name.size()) });
        m_arena.append(a_name);
        if (!slot) ++m_forms;
        slot = static_cast<std::uint32_t>(m_entries.size());
        IndexName(slot);
    }

    // Form with that EditorID (case-insensitive); the first-added form wins a shared name.
    std::optional<std::uint32_t> Find(std::string_view a_name)
    {
        std::scoped_lock lock(m_mutex);
        if (m_entries.empty()) return std::nullopt;
        const auto mask = m_byName.size() - 1;
        for (auto i = HashName(a_name) & mask; m_byName[i]; i = (i + 1) & mask) {
            const auto entry = m_byName[i];
            const auto formID = m_entries[entry - 1].formID;
            if (CompareNoCase(NameOf(entry - 1), a_name) == 0 && IdSlot(formID) == entry) return formID;
        }
        return std::nullopt;
    }

    std::string Name(std::uint32_t a_formID)
    {
        std::scoped_lock lock(m_mutex);
        if (m_entries.empty()) return {};
        const auto entry = IdSlot(a_formID);
        return entry ? std::string(NameOf(entry - 1)) : std::string();
    }

    std::size_t Size()
    {
        std::scoped_lock lock(m_mutex);
        return m_forms;
    }

private:
    struct Entry
    {
        std::uint32_t formID;
        std::uint32_t offset;
        std::uint16_t length;
    };

    static std::size_t HashId(std::uint32_t a_id)
    {
        a_id *= 0x9E3779B1u;
        return a_id ^ (a_id >> 15);
    }

    static std::size_t HashName(std::string_view a_name)
    {
        std::uint32_t hash = 2166136261u;
        for (const char c : a_name) hash = (hash ^ static_cast<unsigned char>(LowerAscii(c))) * 16777619u;
        return hash ^ (hash >> 15);
    }

    std::string_view NameOf(std::uint32_t a_index) const { return { m_arena.data() + m_entries[a_index].offset, m_entries[a_index].length }; }

    // The form's slot, or the empty one it would take.
    std::uint32_t& IdSlot(std::uint32_t a_formID)
    {
        const auto mask = m_byId.size() - 1;
        auto i = HashId(a_formID) & mask;
        while (m_byId[i] && m_entries[m_byId[i] - 1].formID != a_formID) i = (i + 1) & mask;
        return m_byId[i];
    }

    void IndexName(std::uint32_t a_entry)
    {
        const auto mask = m_byName.size() - 1;
        auto i = HashName(NameOf(a_entry - 1)) & mask;
        while (m_byName[i]) i = (i + 1) & mask;
        m_byName[i] = a_entry;
    }

    void Grow()
    {
        const auto size = std::max<std::size_t>(m_byId.size() * 2, 1024);
        m_byId.assign(size, 0);
        m_byName.assign(size, 0);
        const auto count = static_cast<std::uint32_t>(m_entries.size());
        for (std::uint32_t entry = 1; entry <= count; ++entry) IdSlot(m_entries[entry - 1].formID) = entry;
        for (std::uint32_t entry = 1; entry <= count; ++entry) IndexName(entry);
    }

    std::mutex m_mutex;
    std::string m_arena;
    std::vector<Entry> m_entries;
    // Open-addressed hash tables of entry number + 1 (0 = empty), a power of two and at most half full, so every
    // probe ends. A replaced entry stays in m_byName; Find skips it because m_byId names the form's newest one.
    std::vector<std::uint32_t> m_byId;
    std::vector<std::uint32_t> m_byName;
    std::size_t m_forms = 0;
};

}  // namespace fusionpapyrus::edid::pure
