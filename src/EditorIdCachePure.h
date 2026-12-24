#pragma once

// Game-free EditorID <-> FormID map behind the SetFormEditorID hook (EditorIdCache.cpp). Names live in one arena
// (no per-string heap node): ~12 bytes of entry + name + ~8 bytes of index per form. Thread-safe: the loader may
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
    // A form seen again (an override re-sending its EditorID) replaces its earlier name. Empty names are ignored.
    void Add(std::uint32_t a_formID, std::string_view a_name)
    {
        if (a_name.empty() || a_name.size() > 0xFFFF) return;
        std::scoped_lock lock(m_mutex);
        m_entries.push_back({ a_formID, static_cast<std::uint32_t>(m_arena.size()), static_cast<std::uint16_t>(a_name.size()) });
        m_arena.append(a_name);
        m_dirty = true;
    }

    // Form with that EditorID (case-insensitive); the first-added form wins a shared name.
    std::optional<std::uint32_t> Find(std::string_view a_name)
    {
        std::scoped_lock lock(m_mutex);
        Rebuild();
        const auto it = std::lower_bound(m_byName.begin(), m_byName.end(), a_name,
            [&](std::uint32_t i, std::string_view n) { return CompareNoCase(NameOf(i), n) < 0; });
        if (it == m_byName.end() || CompareNoCase(NameOf(*it), a_name) != 0) return std::nullopt;
        return m_entries[*it].formID;
    }

    std::string Name(std::uint32_t a_formID)
    {
        std::scoped_lock lock(m_mutex);
        Rebuild();
        const auto it = std::lower_bound(m_byId.begin(), m_byId.end(), a_formID,
            [&](std::uint32_t i, std::uint32_t id) { return m_entries[i].formID < id; });
        return it != m_byId.end() && m_entries[*it].formID == a_formID ? std::string(NameOf(*it)) : std::string();
    }

    std::size_t Size()
    {
        std::scoped_lock lock(m_mutex);
        Rebuild();
        return m_byId.size();
    }

private:
    struct Entry
    {
        std::uint32_t formID;
        std::uint32_t offset;
        std::uint16_t length;
    };

    std::string_view NameOf(std::uint32_t a_index) const { return { m_arena.data() + m_entries[a_index].offset, m_entries[a_index].length }; }

    // Indexes hold entry numbers; only the newest entry of each form is live.
    void Rebuild()
    {
        if (!m_dirty) return;
        m_dirty = false;
        std::vector<std::uint32_t> all(m_entries.size());
        for (std::uint32_t i = 0; i < all.size(); ++i) all[i] = i;
        std::sort(all.begin(), all.end(), [&](std::uint32_t a, std::uint32_t b) {
            return m_entries[a].formID != m_entries[b].formID ? m_entries[a].formID < m_entries[b].formID : a < b;
        });
        m_byId.clear();
        for (std::size_t i = 0; i < all.size(); ++i)
            if (i + 1 == all.size() || m_entries[all[i + 1]].formID != m_entries[all[i]].formID) m_byId.push_back(all[i]);
        m_byName = m_byId;
        std::sort(m_byName.begin(), m_byName.end(), [&](std::uint32_t a, std::uint32_t b) {
            const auto c = CompareNoCase(NameOf(a), NameOf(b));
            return c != 0 ? c < 0 : a < b;
        });
    }

    std::mutex m_mutex;
    std::string m_arena;
    std::vector<Entry> m_entries;
    std::vector<std::uint32_t> m_byId;
    std::vector<std::uint32_t> m_byName;
    bool m_dirty = false;
};

}  // namespace fusionpapyrus::edid::pure
