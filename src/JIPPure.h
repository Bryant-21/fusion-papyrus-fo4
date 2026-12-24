#pragma once

// Game-free helpers behind the Fusion:JIP natives, so tests/ can check them on the host. Behaviour follows JIP LN
// NVSE's documented/observable semantics (names, argument rules, results); the code is our own.
//
// Auxiliary variables and ref-map arrays live in Fusion:Store (co-save record 'STOR'), under the store mods
// kAuxMod / kRefMapMod:
//   aux variable  : Scope{kAuxMod, owner, session}, key = name, entry = List (one JIP value per index)
//   ref-map array : Scope{kRefMapMod, keyRef, session}, key = name, entry = one Value
// A leading '*' makes a variable temporary (session store, never saved); the '*' is not part of the key.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <map>
#include <optional>
#include <regex>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "Store.h"

namespace fusionpapyrus::jip::pure {
using store::FormID;
using store::FormRef;
using store::List;
using store::Value;

inline constexpr std::string_view kAuxMod = "JIP:Aux";
inline constexpr std::string_view kRefMapMod = "JIP:RefMap";

// JIP's value type codes (AuxiliaryVariableGetType / RefMapArrayGetType).
inline constexpr std::int32_t kTypeNone = 0, kTypeNumber = 1, kTypeForm = 2, kTypeString = 4;

inline std::int32_t TypeOf(const Value& v)
{
    if (std::holds_alternative<std::string>(v)) return kTypeString;
    if (std::holds_alternative<FormRef>(v)) return kTypeForm;
    return kTypeNumber;
}

struct VarName {
    std::string key;
    bool session{};
};

// "" -> nothing; "*name" -> temporary. Names starting with '_' (after the '*') are JIP's public variables.
inline std::optional<VarName> ParseVarName(std::string_view a_name)
{
    VarName v;
    if (!a_name.empty() && a_name.front() == '*') {
        v.session = true;
        a_name.remove_prefix(1);
    }
    if (a_name.empty() || a_name.size() > store::kMaxNameBytes) return std::nullopt;
    v.key = a_name;
    return v;
}

inline bool IsPublic(std::string_view a_key) { return !a_key.empty() && a_key.front() == '_'; }

// GetAll / EraseAll type argument: bit 0 = temporary variables, > 1 = public ones.
inline bool TypeSession(std::int32_t a_type) { return (a_type & 1) != 0; }
inline bool TypePublic(std::int32_t a_type) { return a_type > 1; }

// ---------------------------------------------------------------------------------------------------------
// Auxiliary variables: per owner form, named arrays of mixed values.
// ---------------------------------------------------------------------------------------------------------

inline store::Scope AuxScope(const VarName& a_name, FormID a_owner) { return { kAuxMod, a_owner, a_name.session }; }

inline std::int32_t AuxSize(const store::Store& a_store, const VarName& a_name, FormID a_owner)
{
    return a_owner ? a_store.Count(AuxScope(a_name, a_owner), a_name.key) : 0;
}

// Index < 0 reads the last value; past the end reads nothing.
inline std::optional<Value> AuxGet(const store::Store& a_store, const VarName& a_name, FormID a_owner, std::int32_t a_index)
{
    if (!a_owner) return std::nullopt;
    return a_store.Read(AuxScope(a_name, a_owner), [&](const store::Bucket* b) -> std::optional<Value> {
        if (!b) return std::nullopt;
        const auto it = b->find(a_name.key);
        if (it == b->end()) return std::nullopt;
        const auto* list = std::get_if<List>(&it->second);
        if (!list || list->empty()) return std::nullopt;
        if (a_index < 0) return list->back();
        if (a_index >= static_cast<std::int32_t>(list->size())) return std::nullopt;
        return (*list)[a_index];
    });
}

// Index < 0 or == size appends, < size overwrites, > size fails; a missing variable is only created by index <= 0.
inline bool AuxSet(store::Store& a_store, const VarName& a_name, FormID a_owner, std::int32_t a_index, Value a_value)
{
    if (!a_owner) return false;
    if (const auto* s = std::get_if<std::string>(&a_value); s && s->size() > store::kMaxStringBytes) return false;
    return a_store.Edit(AuxScope(a_name, a_owner), [&](store::Bucket& b) {
        auto it = b.find(a_name.key);
        if (it == b.end()) {
            if (a_index > 0 || b.size() >= store::kMaxKeys) return false;
            it = b.emplace(a_name.key, List{}).first;
        }
        auto* list = std::get_if<List>(&it->second);
        if (!list) return false;
        const auto size = static_cast<std::int32_t>(list->size());
        if (a_index < 0 || a_index == size) {
            if (list->size() >= store::kMaxElements) return false;
            list->push_back(std::move(a_value));
        } else if (a_index < size) {
            (*list)[a_index] = std::move(a_value);
        } else {
            return false;
        }
        return true;
    });
}

// Index >= 0 erases that value and returns the remaining size (-1 when it did not exist); index < 0 erases the
// whole variable and returns -1, as JIP does.
inline std::int32_t AuxErase(store::Store& a_store, const VarName& a_name, FormID a_owner, std::int32_t a_index)
{
    if (!a_owner) return -1;
    if (a_index < 0) {
        a_store.Remove(AuxScope(a_name, a_owner), a_name.key);
        return -1;
    }
    return a_store.Edit(AuxScope(a_name, a_owner), [&](store::Bucket& b) -> std::int32_t {
        const auto it = b.find(a_name.key);
        auto* list = it == b.end() ? nullptr : std::get_if<List>(&it->second);
        if (!list || a_index >= static_cast<std::int32_t>(list->size())) return -1;
        list->erase(list->begin() + a_index);
        const auto size = static_cast<std::int32_t>(list->size());
        if (!size) b.erase(it);
        return size;
    });
}

inline List AuxValues(const store::Store& a_store, const VarName& a_name, FormID a_owner)
{
    return a_owner ? a_store.ListAll(AuxScope(a_name, a_owner), a_name.key).value_or(List{}) : List{};
}

// Replaces the variable with a_values; returns their count (0 = nothing written).
inline std::int32_t AuxAssign(store::Store& a_store, const VarName& a_name, FormID a_owner, List a_values)
{
    if (!a_owner || a_values.empty() || a_values.size() > store::kMaxElements) return 0;
    const auto count = static_cast<std::int32_t>(a_values.size());
    const bool ok = a_store.Edit(AuxScope(a_name, a_owner), [&](store::Bucket& b) {
        if (!b.contains(a_name.key) && b.size() >= store::kMaxKeys) return false;
        b.insert_or_assign(a_name.key, store::Entry{ std::move(a_values) });
        return true;
    });
    return ok ? count : 0;
}

// Every variable of one kind (a_type: see TypeSession/TypePublic) held by a_owner, by name.
inline std::vector<std::pair<std::string, List>> AuxAll(const store::Store& a_store, std::int32_t a_type, FormID a_owner)
{
    std::vector<std::pair<std::string, List>> out;
    if (!a_owner) return out;
    a_store.Read({ kAuxMod, a_owner, TypeSession(a_type) }, [&](const store::Bucket* b) {
        if (!b) return;
        for (const auto& [key, entry] : *b) {
            if (const auto* list = std::get_if<List>(&entry); list && IsPublic(key) == TypePublic(a_type)) out.emplace_back(key, *list);
        }
    });
    return out;
}

inline void AuxEraseAll(store::Store& a_store, std::int32_t a_type, FormID a_owner)
{
    if (!a_owner) return;
    a_store.Edit({ kAuxMod, a_owner, TypeSession(a_type) }, [&](store::Bucket& b) {
        std::erase_if(b, [&](const auto& kv) { return IsPublic(kv.first) == TypePublic(a_type); });
    });
}

// ---------------------------------------------------------------------------------------------------------
// Ref-map arrays: one value per key form, per array name.
// ---------------------------------------------------------------------------------------------------------

inline store::Scope RefMapScope(const VarName& a_name, FormID a_key) { return { kRefMapMod, a_key, a_name.session }; }

inline std::vector<FormID> RefMapKeys(const store::Store& a_store, const VarName& a_name)
{
    std::vector<FormID> keys;
    for (const auto id : a_store.Owners(kRefMapMod, a_name.session)) {
        if (id && a_store.KindOf(RefMapScope(a_name, id), a_name.key) != store::Kind::kNone) keys.push_back(id);
    }
    return keys;
}

inline std::optional<Value> RefMapGet(const store::Store& a_store, const VarName& a_name, FormID a_key)
{
    return a_key ? a_store.Get(RefMapScope(a_name, a_key), a_name.key) : std::nullopt;
}

inline bool RefMapSet(store::Store& a_store, const VarName& a_name, FormID a_key, Value a_value)
{
    return a_key && a_store.Set(RefMapScope(a_name, a_key), a_name.key, std::move(a_value));
}

// Returns the array's size after erasing (0 when it is now gone or the key was absent from an empty array).
inline std::int32_t RefMapErase(store::Store& a_store, const VarName& a_name, FormID a_key)
{
    if (!a_key || !a_store.Remove(RefMapScope(a_name, a_key), a_name.key)) return 0;
    return static_cast<std::int32_t>(RefMapKeys(a_store, a_name).size());
}

inline void RefMapDestroy(store::Store& a_store, const VarName& a_name)
{
    for (const auto id : RefMapKeys(a_store, a_name)) a_store.Remove(RefMapScope(a_name, id), a_name.key);
}

// Drops keys whose form no longer exists; returns the remaining size.
template <class Exists>
std::int32_t RefMapValidate(store::Store& a_store, const VarName& a_name, Exists&& a_exists)
{
    std::int32_t size = 0;
    for (const auto id : RefMapKeys(a_store, a_name)) {
        if (a_exists(id)) ++size;
        else a_store.Remove(RefMapScope(a_name, id), a_name.key);
    }
    return size;
}

// The first key after a_after (or the first key) with its value: RefMapArrayGetFirst/GetNext.
inline std::optional<std::pair<FormID, Value>> RefMapNext(const store::Store& a_store, const VarName& a_name, std::optional<FormID> a_after)
{
    for (const auto id : RefMapKeys(a_store, a_name)) {
        if (a_after && id <= *a_after) continue;
        if (auto v = RefMapGet(a_store, a_name, id)) return std::pair{ id, std::move(*v) };
    }
    return std::nullopt;
}

// Every array of one kind (a_type as for AuxAll) with its keys, by name.
inline std::map<std::string, std::vector<FormID>, store::ILess> RefMapAll(const store::Store& a_store, std::int32_t a_type)
{
    std::map<std::string, std::vector<FormID>, store::ILess> out;
    for (const auto id : a_store.Owners(kRefMapMod, TypeSession(a_type))) {
        if (!id) continue;
        for (const auto& key : a_store.Keys({ kRefMapMod, id, TypeSession(a_type) })) {
            if (IsPublic(key) == TypePublic(a_type)) out[key].push_back(id);
        }
    }
    return out;
}

// ---------------------------------------------------------------------------------------------------------
// Reference strings (RefToString / StringToRef): "Plugin.esp:XXXXXX" or ":XXXXXX" for a created form.
// ---------------------------------------------------------------------------------------------------------

inline std::string RefString(std::string_view a_plugin, FormID a_localID)
{
    char hex[16];
    std::snprintf(hex, sizeof(hex), "%06X", a_localID);
    return std::string(a_plugin) + ":" + hex;
}

inline std::optional<FormID> ParseHex(std::string_view a_text)
{
    if (a_text.starts_with("0x") || a_text.starts_with("0X")) a_text.remove_prefix(2);
    if (a_text.empty() || a_text.size() > 8) return std::nullopt;
    FormID id = 0;
    for (const char c : a_text) {
        const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (d < 0) return std::nullopt;
        id = id << 4 | static_cast<FormID>(d);
    }
    return id;
}

struct RefText {
    std::optional<std::string> plugin;  // set for "plugin:hex" ("" = created form, ":hex")
    std::optional<FormID> id;           // the hex part, or the whole text read as hex
};

inline RefText ParseRefString(std::string_view a_text)
{
    RefText r;
    if (const auto colon = a_text.find(':'); colon != std::string_view::npos) {
        r.plugin = std::string(a_text.substr(0, colon));
        r.id = ParseHex(a_text.substr(colon + 1));
    } else {
        r.id = ParseHex(a_text);
    }
    return r;
}

// ---------------------------------------------------------------------------------------------------------
// Files. JIP paths: FileExists / GetFilesInFolder under Data\, INI files under Data\config\, Read/WriteStringToFile
// relative to the game folder. Absolute paths and ".." are refused (scripts cannot leave the game folder).
// ---------------------------------------------------------------------------------------------------------

inline std::optional<std::string> SafeRelativePath(std::string_view a_path)
{
    std::string p(a_path);
    std::ranges::replace(p, '/', '\\');
    if (p.empty() || p.front() == '\\' || p.find(':') != std::string::npos) return std::nullopt;
    std::size_t start = 0;
    while (start <= p.size()) {
        const auto end = std::min(p.find('\\', start), p.size());
        if (p.substr(start, end - start) == "..") return std::nullopt;
        start = end + 1;
    }
    return p;
}

// Data\config\<file> with the extension forced to .ini (JIP's rule: the text after the last '.' is replaced).
// ".." climbs from config but never out of Data\ (KEYWORDS reads "..\KEYWORDS\x.ini" = Data\KEYWORDS\x.ini).
inline std::optional<std::string> IniPath(std::string_view a_file)
{
    std::string p(a_file);
    std::ranges::replace(p, '/', '\\');
    if (p.empty() || p.front() == '\\' || p.find(':') != std::string::npos) return std::nullopt;
    std::vector<std::string> parts{ "config" };
    std::size_t start = 0;
    while (start <= p.size()) {
        const auto end = std::min(p.find('\\', start), p.size());
        const auto part = p.substr(start, end - start);
        if (part == "..") {
            if (parts.empty()) return std::nullopt;
            parts.pop_back();
        } else if (!part.empty() && part != ".") {
            parts.push_back(part);
        }
        start = end + 1;
    }
    if (parts.empty()) return std::nullopt;
    std::string out = "Data";
    for (const auto& part : parts) out += "\\" + part;
    if (const auto dot = out.rfind('.'); dot != std::string::npos && dot > out.rfind('\\')) out.resize(dot);
    return out + ".ini";
}

// "Section:Key" (or Section/Key, Section\Key) -> {section, key}; nothing when either part is missing.
inline std::optional<std::pair<std::string, std::string>> SplitIniKey(std::string_view a_name)
{
    const auto at = a_name.find_first_of(":/\\");
    if (at == std::string_view::npos || at == 0 || at + 1 == a_name.size()) return std::nullopt;
    return std::pair{ std::string(a_name.substr(0, at)), std::string(a_name.substr(at + 1)) };
}

// ReadStringFromFile: from 1-based line a_startAt (0/1 = first line), a_lineCount lines (< 0 = to the end, 0 = none).
inline std::string SliceLines(std::string_view a_text, std::int32_t a_startAt, std::int32_t a_lineCount)
{
    if (a_lineCount == 0) return {};
    std::size_t pos = 0;
    for (auto skip = a_startAt - 1; skip > 0; --skip) {
        const auto nl = a_text.find('\n', pos);
        if (nl == std::string_view::npos) return {};
        pos = nl + 1;
    }
    auto end = a_text.size();
    auto at = pos;
    for (auto n = a_lineCount; n > 0; --n) {
        const auto nl = a_text.find('\n', at);
        if (nl == std::string_view::npos) break;
        if (n == 1) end = nl > pos && a_text[nl - 1] == '\r' ? nl - 1 : nl;
        at = nl + 1;
    }
    return std::string(a_text.substr(pos, end - pos));
}

inline std::string TimeStamp(const std::tm& a_time)
{
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d-%02d-%02d", a_time.tm_hour, a_time.tm_min, a_time.tm_sec);
    return buf;
}

// ---------------------------------------------------------------------------------------------------------
// Regex (sv_RegexMatch / Search / Replace): ECMAScript; an invalid pattern matches nothing.
// ---------------------------------------------------------------------------------------------------------

inline bool RegexMatch(const std::string& a_text, const std::string& a_pattern)
{
    try {
        return std::regex_match(a_text, std::regex(a_pattern));
    } catch (const std::regex_error&) {
        return false;
    }
}

inline std::vector<std::string> RegexSearch(const std::string& a_text, const std::string& a_pattern)
{
    std::vector<std::string> out;
    try {
        const std::regex rx(a_pattern);
        for (std::sregex_iterator it(a_text.begin(), a_text.end(), rx), end; it != end; ++it) {
            if (!it->str().empty()) out.push_back(it->str());
        }
    } catch (const std::regex_error&) {
    }
    return out;
}

// JIP's argument is "replacement|pattern".
inline std::string RegexReplace(const std::string& a_text, std::string_view a_replaceAndPattern)
{
    const auto bar = a_replaceAndPattern.find('|');
    if (bar == std::string_view::npos || bar + 1 == a_replaceAndPattern.size()) return {};
    try {
        return std::regex_replace(a_text, std::regex(std::string(a_replaceAndPattern.substr(bar + 1))), std::string(a_replaceAndPattern.substr(0, bar)));
    } catch (const std::regex_error&) {
        return {};
    }
}

// ---------------------------------------------------------------------------------------------------------
// NIF block rotation: Euler angles in degrees, X then Y then Z (Gamebryo's FromEulerAnglesXYZ order).
// shortcut: the axis order/sign convention is checked by round trip only, not against JIP in game; verify when a
// converted mod's rotated nodes look wrong.
// ---------------------------------------------------------------------------------------------------------

using Mat3 = std::array<std::array<float, 3>, 3>;
inline constexpr double kDegToRad = 3.14159265358979323846 / 180.0;

inline Mat3 FromEulerXYZ(float a_x, float a_y, float a_z)
{
    const double x = a_x * kDegToRad, y = a_y * kDegToRad, z = a_z * kDegToRad;
    const double cx = std::cos(x), sx = std::sin(x), cy = std::cos(y), sy = std::sin(y), cz = std::cos(z), sz = std::sin(z);
    // Rx * Ry * Rz
    return { { { float(cy * cz), float(-cy * sz), float(sy) },
        { float(sx * sy * cz + cx * sz), float(-sx * sy * sz + cx * cz), float(-sx * cy) },
        { float(-cx * sy * cz + sx * sz), float(cx * sy * sz + sx * cz), float(cx * cy) } } };
}

inline std::array<float, 3> ToEulerXYZ(const Mat3& m)
{
    const double sy = std::clamp(static_cast<double>(m[0][2]), -1.0, 1.0);
    const double y = std::asin(sy);
    double x, z;
    if (std::abs(sy) < 0.99999) {
        x = std::atan2(-m[1][2], m[2][2]);
        z = std::atan2(-m[0][1], m[0][0]);
    } else {
        x = std::atan2(m[2][1], m[1][1]);
        z = 0.0;
    }
    return { float(x / kDegToRad), float(y / kDegToRad), float(z / kDegToRad) };
}

inline Mat3 Mul(const Mat3& a, const Mat3& b)
{
    Mat3 r{};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            for (int k = 0; k < 3; ++k) r[i][j] += a[i][k] * b[k][j];
    return r;
}

inline Mat3 Transpose(const Mat3& m)
{
    Mat3 r{};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) r[i][j] = m[j][i];
    return r;
}
}
