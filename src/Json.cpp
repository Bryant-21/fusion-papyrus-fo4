#include "Json.h"
#include "ScriptPath.h"

#include <toml.hpp>

#include <algorithm>
#include <charconv>
#include <format>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace fusionpapyrus::json {
namespace {
namespace fs = std::filesystem;

constexpr int kMaxNesting = 512;  // dump() recurses; a deeper file is refused instead of risking the stack

char Lower(char c)
{
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

bool EndsWithI(std::string_view s, std::string_view suffix)
{
    return s.size() >= suffix.size() &&
           std::ranges::equal(s.substr(s.size() - suffix.size()), suffix, {}, Lower, Lower);
}

json FromToml(const toml::value& v)
{
    switch (v.type()) {
    case toml::value_t::boolean: return v.as_boolean();
    case toml::value_t::integer: return v.as_integer();
    case toml::value_t::floating: return v.as_floating();
    case toml::value_t::string: return v.as_string();
    case toml::value_t::array: {
        json out = json::array();
        for (const auto& item : v.as_array()) out.push_back(FromToml(item));
        return out;
    }
    case toml::value_t::table: {
        json out = json::object();
        for (const auto& [key, item] : v.as_table()) out[key] = FromToml(item);
        return out;
    }
    case toml::value_t::empty: return nullptr;
    default: return toml::format(v);  // dates and times as their TOML text
    }
}
}

std::optional<std::string> SafeRelative(std::string_view file)
{
    if (file.empty() || file.size() > kMaxPathBytes) return std::nullopt;
    if (file.front() == '/' || file.front() == '\\') return std::nullopt;
    std::string out;
    for (const char c : file) {
        if (static_cast<unsigned char>(c) < 0x20 || std::string_view(":*?\"<>|").contains(c)) return std::nullopt;
        out.push_back(c == '\\' ? '/' : c);
    }
    for (std::size_t at = 0; at <= out.size();) {
        const auto end = std::min(out.find('/', at), out.size());
        const std::string_view segment(out.data() + at, end - at);
        // Windows drops trailing dots and spaces, so ". ." or "..." could still mean "..".
        if (segment.empty() || segment.back() == '.' || segment.back() == ' ' || segment.front() == ' ') return std::nullopt;
        at = end + 1;
    }
    if ((!EndsWithI(out, ".json") && !EndsWithI(out, ".toml")) || !ScriptPath(out)) return std::nullopt;
    return out;
}

bool IsToml(std::string_view safeFile)
{
    return EndsWithI(safeFile, ".toml");
}

std::optional<std::vector<Segment>> ParsePath(std::string_view path)
{
    std::vector<Segment> out;
    std::size_t i = 0;
    while (i < path.size()) {
        if (path[i] == '[') {
            const auto close = path.find(']', i);
            if (close == std::string_view::npos || close == i + 1) return std::nullopt;
            std::size_t index{};
            const auto [ptr, ec] = std::from_chars(path.data() + i + 1, path.data() + close, index);
            if (ec != std::errc{} || ptr != path.data() + close) return std::nullopt;
            out.emplace_back(index);
            i = close + 1;
            continue;
        }
        if (!out.empty()) {
            if (path[i] != '.') return std::nullopt;  // "a[0]b"
            ++i;
        }
        const auto end = std::min(path.find_first_of(".[", i), path.size());
        if (end == i) return std::nullopt;  // "a..b", ".a", "a."
        out.emplace_back(std::string(path.substr(i, end - i)));
        i = end;
    }
    if (!path.empty() && path.back() == '.') return std::nullopt;
    if (out.size() > kMaxDepth) return std::nullopt;
    return out;
}

const json* Find(const json& root, const std::vector<Segment>& path)
{
    const json* node = &root;
    for (const auto& segment : path) {
        if (const auto* key = std::get_if<std::string>(&segment)) {
            if (!node->is_object()) return nullptr;
            const auto found = node->find(*key);
            if (found == node->end()) return nullptr;
            node = &*found;
        } else {
            const auto index = std::get<std::size_t>(segment);
            if (!node->is_array() || index >= node->size()) return nullptr;
            node = &(*node)[index];
        }
    }
    return node;
}

json* Create(json& root, const std::vector<Segment>& path)
{
    // Check first so a refused path leaves the document untouched.
    const json* node = &root;
    bool missing = false;
    for (const auto& segment : path) {
        const auto* key = std::get_if<std::string>(&segment);
        if (missing) {
            if (!key && std::get<std::size_t>(segment) != 0) return nullptr;
            continue;
        }
        if (node->is_null()) {
            missing = true;
            if (!key && std::get<std::size_t>(segment) != 0) return nullptr;
        } else if (key) {
            if (!node->is_object()) return nullptr;
            const auto found = node->find(*key);
            if (found == node->end()) missing = true;
            else node = &*found;
        } else {
            const auto index = std::get<std::size_t>(segment);
            if (!node->is_array() || index > node->size()) return nullptr;
            if (index == node->size()) missing = true;
            else node = &(*node)[index];
        }
    }
    json* out = &root;
    for (const auto& segment : path) {
        if (const auto* key = std::get_if<std::string>(&segment)) {
            out = &(*out)[*key];  // null becomes an object
        } else {
            const auto index = std::get<std::size_t>(segment);
            if (out->is_null()) *out = json::array();
            if (index == out->size()) out->push_back(nullptr);
            out = &(*out)[index];
        }
    }
    return out;
}

bool Erase(json& root, const std::vector<Segment>& path)
{
    if (path.empty()) {
        root = json::object();
        return true;
    }
    auto* parent = const_cast<json*>(Find(root, {path.begin(), path.end() - 1}));
    if (!parent) return false;
    if (const auto* key = std::get_if<std::string>(&path.back())) return parent->is_object() && parent->erase(*key) > 0;
    const auto index = std::get<std::size_t>(path.back());
    if (!parent->is_array() || index >= parent->size()) return false;
    parent->erase(index);
    return true;
}

std::optional<FormString> ParseForm(std::string_view text)
{
    const auto bar = text.rfind('|');
    if (bar == std::string_view::npos || bar == 0) return std::nullopt;
    auto id = text.substr(bar + 1);
    if (id.starts_with("0x") || id.starts_with("0X")) id.remove_prefix(2);
    std::uint32_t local{};
    const auto [ptr, ec] = std::from_chars(id.data(), id.data() + id.size(), local, 16);
    if (id.empty() || id.size() > 8 || ec != std::errc{} || ptr != id.data() + id.size()) return std::nullopt;
    return FormString{std::string(text.substr(0, bar)), local};
}

std::string FormatForm(std::string_view plugin, std::uint32_t localID)
{
    return std::format("{}|0x{:X}", plugin, localID);
}

std::optional<json> ParseText(std::string_view text, bool isToml, std::string& error)
{
    if (isToml) {
        auto result = toml::try_parse_str(std::string(text));
        if (result.is_err()) {
            for (const auto& e : result.unwrap_err()) error += toml::format_error(e);
            return std::nullopt;
        }
        return FromToml(result.unwrap());
    }
    try {
        const json::parser_callback_t depth = [](int d, json::parse_event_t, json&) {
            if (d > kMaxNesting) throw std::runtime_error("nested deeper than 512 levels");
            return true;
        };
        return json::parse(text, depth, true, true);  // comments allowed (hand-edited config files)
    } catch (const std::exception& e) {
        error = e.what();
        return std::nullopt;
    }
}

std::string Documents::Key(const std::string& safe)
{
    std::string key = safe;
    std::ranges::transform(key, key.begin(), Lower);
    return key;
}

Documents::Doc Documents::ReadFile(const std::string& safe) const
{
    Doc doc;
    doc.file = root_ / *ScriptPath(safe);
    doc.readOnly = IsToml(safe);
    std::error_code ec;
    if (!fs::is_regular_file(doc.file, ec)) return doc;  // a new file
    const auto size = fs::file_size(doc.file, ec);
    if (ec || size > kMaxFileBytes) {
        doc.error = ec ? ec.message() : std::format("larger than {} bytes", kMaxFileBytes);
        doc.readOnly = true;
        return doc;
    }
    std::ifstream in(doc.file, std::ios::binary);
    std::string text(static_cast<std::size_t>(size), '\0');
    if (!in.read(text.data(), static_cast<std::streamsize>(size))) {
        doc.error = "could not read the file";
        doc.readOnly = true;
        return doc;
    }
    if (auto parsed = ParseText(text, IsToml(safe), doc.error)) {
        doc.data = std::move(*parsed);
    } else {
        doc.readOnly = true;  // never overwrite a file we could not parse
    }
    return doc;
}

Documents::Doc* Documents::Open(std::string_view file)
{
    const auto safe = SafeRelative(file);
    if (!safe) return nullptr;
    const auto key = Key(*safe);
    if (const auto found = docs_.find(key); found != docs_.end()) return &found->second;
    if (docs_.size() >= kMaxDocuments) return nullptr;
    return &docs_.emplace(key, ReadFile(*safe)).first->second;
}

bool Documents::Load(std::string_view file)
{
    const std::scoped_lock lock(mutex_);
    const auto safe = SafeRelative(file);
    if (!safe) return false;
    docs_.erase(Key(*safe));
    const auto* doc = Open(file);
    std::error_code ec;
    return doc && doc->error.empty() && fs::is_regular_file(doc->file, ec);
}

bool Documents::Save(std::string_view file)
{
    const std::scoped_lock lock(mutex_);
    return SaveLocked(file);
}

bool Documents::SaveLocked(std::string_view file)
{
    const auto safe = SafeRelative(file);
    if (!safe) return false;
    const auto found = docs_.find(Key(*safe));
    if (found == docs_.end() || found->second.readOnly) return false;
    auto& doc = found->second;
    const auto text = doc.data.dump(2, ' ', false, json::error_handler_t::replace);
    if (text.size() > kMaxFileBytes) {
        doc.error = std::format("not saved: larger than {} bytes", kMaxFileBytes);
        return false;
    }
    std::error_code ec;
    fs::create_directories(doc.file.parent_path(), ec);
    auto temp = doc.file;
    temp += ".tmp";
    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        out.write(text.data(), static_cast<std::streamsize>(text.size()));
        out.close();  // a small document is only flushed here, so a full disk shows up at close, not at write
        if (!out) {
            doc.error = "not saved: could not write the file";
            fs::remove(temp, ec);
            return false;
        }
    }
    fs::rename(temp, doc.file, ec);  // replaces the old file only once the new one is complete
    if (ec) {
        doc.error = "not saved: " + ec.message();
        fs::remove(temp, ec);
        return false;
    }
    return true;
}

void Documents::Unload(std::string_view file, bool save)
{
    const std::scoped_lock lock(mutex_);
    // A failed save keeps the edits and the error in memory; one lock so no setter lands between save and eviction.
    if (save && !SaveLocked(file)) return;
    if (const auto safe = SafeRelative(file)) docs_.erase(Key(*safe));
}

std::string Documents::Errors(std::string_view file)
{
    const std::scoped_lock lock(mutex_);
    const auto safe = SafeRelative(file);
    if (!safe) return "path refused: a .json or .toml file relative to Data, without ':' or '..'";
    const auto found = docs_.find(Key(*safe));
    return found == docs_.end() ? std::string{} : found->second.error;
}

bool Documents::Exists(std::string_view file) const
{
    const auto safe = SafeRelative(file);
    std::error_code ec;
    return safe && fs::is_regular_file(root_ / *ScriptPath(*safe), ec);
}
}
