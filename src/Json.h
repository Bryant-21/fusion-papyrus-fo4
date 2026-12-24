#pragma once
// Fusion:Json core: JSON documents (read/write) and TOML documents (read-only, converted to JSON) under the game's
// Data folder. Game-free (host tests compile it); JsonPapyrus.cpp binds it.
#include <nlohmann/json.hpp>

#include <cstdint>
#include <filesystem>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace fusionpapyrus::json {
using nlohmann::json;

inline constexpr std::size_t kMaxFileBytes = 16u << 20;  // per document, on load and on save
inline constexpr std::size_t kMaxDocuments = 256;        // open at once
inline constexpr std::size_t kMaxPathBytes = 260;        // file paths
inline constexpr std::size_t kMaxDepth = 64;             // path segments

// Trust boundary: a data-relative file path with a .json or .toml extension, no drive, root, ':' or '..'.
// Returns it with '/' separators.
std::optional<std::string> SafeRelative(std::string_view file);
bool IsToml(std::string_view safeFile);

// "a.b[2].c": object keys split by '.', array indices in brackets; "" is the document root.
using Segment = std::variant<std::string, std::size_t>;
std::optional<std::vector<Segment>> ParsePath(std::string_view path);
const json* Find(const json& root, const std::vector<Segment>& path);
// Creates missing objects/arrays on the way; an index may be at most the array's size (== size appends).
json* Create(json& root, const std::vector<Segment>& path);
bool Erase(json& root, const std::vector<Segment>& path);

// "Plugin.esp|0x123" (local form ID, hex).
struct FormString {
    std::string plugin;
    std::uint32_t localID{};
};
std::optional<FormString> ParseForm(std::string_view text);
std::string FormatForm(std::string_view plugin, std::uint32_t localID);

std::optional<json> ParseText(std::string_view text, bool toml, std::string& error);

// Open documents, loaded on first use. Thread-safe.
class Documents {
public:
    explicit Documents(std::filesystem::path dataRoot) : root_(std::move(dataRoot)) {}

    // `f(json&)` (write) or `f(const json&)` under the lock. nullopt when the path is refused, the document can't
    // be opened, or a write targets a read-only one (TOML, or a JSON file that failed to parse).
    template <class F>
    auto Read(std::string_view file, F&& f) -> std::optional<decltype(f(std::declval<const json&>()))>
    {
        const std::scoped_lock lock(mutex_);
        auto* doc = Open(file);
        if (!doc) return std::nullopt;
        return f(static_cast<const json&>(doc->data));
    }
    template <class F>
    auto Write(std::string_view file, F&& f) -> std::optional<decltype(f(std::declval<json&>()))>
    {
        const std::scoped_lock lock(mutex_);
        auto* doc = Open(file);
        if (!doc || doc->readOnly) return std::nullopt;
        return f(doc->data);
    }

    bool Load(std::string_view file);  // (re)read from disk, dropping unsaved changes; true when it exists and parsed
    bool Save(std::string_view file);  // JSON only; creates folders; false when refused or not loaded
    void Unload(std::string_view file, bool save);
    std::string Errors(std::string_view file);
    bool Exists(std::string_view file) const;

private:
    struct Doc {
        json data = json::object();
        std::filesystem::path file;
        bool readOnly{};
        std::string error;
    };
    Doc* Open(std::string_view file);
    bool SaveLocked(std::string_view file);
    Doc ReadFile(const std::string& safe) const;
    static std::string Key(const std::string& safe);

    std::filesystem::path root_;
    std::mutex mutex_;
    std::map<std::string, Doc> docs_;
};
}
