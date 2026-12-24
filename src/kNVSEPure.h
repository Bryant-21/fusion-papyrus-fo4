#pragma once
// Game-free bookkeeping of Fusion:kNVSE (tests/knvse_tests.cpp).
#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace fusionpapyrus::knvse::pure {

// One SetActorAnimationPath / SetWeaponAnimationPath registration: actor (0 = every actor), weapon (0 = any), view, path.
struct Key
{
    std::uint32_t actor{};
    std::uint32_t weapon{};
    bool firstPerson{};
    std::string path;  // lower case, backslashes

    bool operator==(const Key&) const = default;
};

inline std::string NormalizePath(std::string a_path)
{
    std::ranges::transform(a_path, a_path.begin(), [](char c) { return c == '/' ? '\\' : static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c); });
    return a_path;
}

// Windows-style wildcard match ('*', '?') of lower-case text.
inline bool Glob(std::string_view a_pattern, std::string_view a_name)
{
    if (a_pattern.empty()) return a_name.empty();
    if (a_pattern.front() == '*') {
        for (std::size_t i = 0; i <= a_name.size(); ++i) {
            if (Glob(a_pattern.substr(1), a_name.substr(i))) return true;
        }
        return false;
    }
    return !a_name.empty() && (a_pattern.front() == '?' || a_pattern.front() == a_name.front()) && Glob(a_pattern.substr(1), a_name.substr(1));
}

// What a folder listing (JIP GetFilesInFolder) for a KF filter answers in a conversion: the names of the KFs the kNVSE
// clip tables list directly in that Data-relative folder. The table sources are meshes-relative and normalized.
inline std::vector<std::string> KfNamesInFolder(const std::vector<std::string>& a_sources, std::string a_folder, std::string a_filter)
{
    a_filter = NormalizePath(a_filter);
    if (!a_filter.ends_with(".kf")) return {};
    a_folder = NormalizePath(a_folder);
    while (a_folder.ends_with('\\')) a_folder.pop_back();
    while (a_folder.starts_with('\\')) a_folder.erase(0, 1);
    for (const std::string_view prefix : { "data\\", "meshes\\" }) {
        if (a_folder.starts_with(prefix)) a_folder.erase(0, prefix.size());
    }
    std::vector<std::string> names;
    for (const auto& source : a_sources) {
        const auto slash = source.rfind('\\');
        const auto folder = slash == std::string::npos ? std::string_view{} : std::string_view(source).substr(0, slash);
        const auto name = source.substr(slash == std::string::npos ? 0 : slash + 1);
        if (folder == a_folder && Glob(a_filter, name) && std::ranges::find(names, name) == names.end()) names.push_back(name);
    }
    return names;
}

// Registrations whose condition lambda decides when the override is on. kNVSE evaluates a condition when it picks an
// animation (every frame with pollCondition); here every registration is polled, and the bridge follows each change.
class Conditions
{
public:
    struct Entry
    {
        Key key;
        bool poll{};
        std::optional<bool> applied;  // what the bridge holds; unset until the first answer
        bool pending{};               // a condition call is in flight
    };

    // Replaces a registration of the same key. Returns whether the bridge held it on (the caller turns it off first).
    bool Add(const Key& a_key, bool a_poll)
    {
        const bool wasOn = Remove(a_key);
        _entries.push_back({ a_key, a_poll, std::nullopt, false });
        return wasOn;
    }

    // Returns whether the bridge held it on.
    bool Remove(const Key& a_key)
    {
        const auto found = std::ranges::find(_entries, a_key, &Entry::key);
        if (found == _entries.end()) return false;
        const bool wasOn = found->applied.value_or(false);
        _entries.erase(found);
        return wasOn;
    }

    // Keys with no call in flight; marks them pending.
    std::vector<Key> StartPoll()
    {
        std::vector<Key> out;
        for (auto& entry : _entries) {
            if (!entry.pending) {
                entry.pending = true;
                out.push_back(entry.key);
            }
        }
        return out;
    }

    // A condition answered (nullopt: the call failed). Returns the state the bridge must take when it changed.
    std::optional<bool> Answer(const Key& a_key, std::optional<bool> a_value)
    {
        const auto found = std::ranges::find(_entries, a_key, &Entry::key);
        if (found == _entries.end()) return std::nullopt;
        found->pending = false;
        if (!a_value || found->applied == a_value) return std::nullopt;
        found->applied = a_value;
        return a_value;
    }

    [[nodiscard]] bool Empty() const { return _entries.empty(); }

private:
    std::vector<Entry> _entries;
};
}
