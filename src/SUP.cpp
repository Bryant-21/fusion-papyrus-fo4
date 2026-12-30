#include "pch.h"

#include "SUP.h"
#include "SUPPure.h"
#include "JohnnyGuitarPure.h"
#include "NVSE.h"

#include <TlHelp32.h>
#include <limits>
#include <random>

namespace fusionpapyrus::sup {
namespace {
using Global = std::monostate;
using nvse::pure::ArrayID;
using nvse::pure::ArrayKind;
using nvse::pure::Element;
using nvse::pure::FormRef;
using nvse::pure::Key;
namespace files = johnnyguitar::pure;

std::mt19937& Random()
{
    thread_local std::mt19937 rng{ std::random_device{}() };
    return rng;
}

std::optional<pure::Ini> LoadIni(const std::string& a_path)
{
    const auto file = files::GameFile(a_path);
    const auto bytes = file ? files::ReadFileBytes(*file, 16 * 1024 * 1024) : std::nullopt;
    if (!bytes) return std::nullopt;
    return pure::Ini::Parse(std::string_view(reinterpret_cast<const char*>(bytes->data()), bytes->size()));
}

ArrayID NewArray(std::vector<Element> a_values)
{
    ArrayID id = 0;
    nvse::WithArrays([&](nvse::pure::ArrayStore& store) { id = store.FromValues(std::move(a_values)); });
    return id;
}

std::vector<Element> Strings(const std::vector<std::string>& a_values) { return { a_values.begin(), a_values.end() }; }

// Local time of a file's creation (0), last access (1) or last write (other).
std::optional<SYSTEMTIME> FileTime(const std::string& a_path, std::int32_t a_which)
{
    const auto file = files::GameFile(a_path);
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (!file || !GetFileAttributesExW(file->c_str(), GetFileExInfoStandard, &data)) return std::nullopt;
    const FILETIME& time = a_which == 0 ? data.ftCreationTime : a_which == 1 ? data.ftLastAccessTime : data.ftLastWriteTime;
    SYSTEMTIME utc{}, local{};
    if (!FileTimeToSystemTime(&time, &utc) || !SystemTimeToTzSpecificLocalTime(nullptr, &utc, &local)) return std::nullopt;
    return local;
}

// SUP searches the high-process actors (not the player): alive non-teammates unless asked, within a_maxDistance
// (0 or less = any distance) of a_center, excluding a_exclude.
std::vector<std::pair<RE::Actor*, float>> Candidates(const RE::NiPoint3& a_center, bool a_includeDead, bool a_includeTeammates, float a_maxDistance, const RE::Actor* a_exclude)
{
    std::vector<std::pair<RE::Actor*, float>> out;
    auto* lists = RE::ProcessLists::GetSingleton();
    if (!lists) return out;
    for (const auto& handle : lists->highActorHandles) {
        const auto actor = handle.get();
        if (!actor || actor.get() == a_exclude || actor->IsDeleted()) continue;
        if (!a_includeDead && actor->IsDead(false)) continue;
        if (!a_includeTeammates && ((actor->niFlags.flags >> 26) & 1)) continue;  // Actor::IsPlayerTeammate
        const float distance = actor->GetPosition().GetDistance(a_center);
        if (a_maxDistance <= 0.0f || distance < a_maxDistance) out.emplace_back(actor.get(), distance);
    }
    return out;
}

RE::Actor* Closest(const RE::NiPoint3& a_center, bool a_dead, bool a_teammates, float a_max, const RE::Actor* a_exclude)
{
    RE::Actor* best = nullptr;
    float bestDistance = std::numeric_limits<float>::max();
    for (const auto& [actor, distance] : Candidates(a_center, a_dead, a_teammates, a_max, a_exclude)) {
        if (distance < bestDistance) best = actor, bestDistance = distance;
    }
    return best;
}

RE::Actor* AnyOf(const RE::NiPoint3& a_center, bool a_dead, bool a_teammates, float a_max, const RE::Actor* a_exclude)
{
    const auto actors = Candidates(a_center, a_dead, a_teammates, a_max, a_exclude);
    if (actors.empty()) return nullptr;
    return actors[std::uniform_int_distribution<std::size_t>(0, actors.size() - 1)(Random())].first;
}

std::string KeyText(const Key& a_key)
{
    return std::holds_alternative<std::string>(a_key) ? std::get<std::string>(a_key) : std::format("{:f}", std::get<double>(a_key));
}

const RE::TESFile* NthFile(std::int32_t a_index)
{
    auto* data = RE::TESDataHandler::GetSingleton();
    if (!data || a_index < 0 || a_index >= static_cast<std::int32_t>(data->compiledFileCollection.files.size())) return nullptr;
    return data->compiledFileCollection.files[a_index];
}
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    using S = std::string;

    // Files and INI (paths relative to the game folder)
    vm.BindNativeMethod(kScript, "GetFileSize", +[](Global, S a_path) -> std::int32_t {
        const auto file = files::GameFile(a_path);
        std::error_code error;
        const auto size = file ? std::filesystem::file_size(*file, error) : 0;
        return file && !error ? static_cast<std::int32_t>(std::min<std::uintmax_t>(size, INT32_MAX)) : -1;
    });
    vm.BindNativeMethod(kScript, "ReadINIFloatFromFile", +[](Global, S a_path, S a_section, S a_key) {
        auto ini = LoadIni(a_path);
        const auto value = ini ? ini->Get(a_section, a_key) : std::nullopt;
        return static_cast<float>(value ? pure::ParseNumber(*value).value_or(0.0) : 0.0);
    });
    vm.BindNativeMethod(kScript, "ReadINIFloatFromFileAlt", +[](Global, S a_path, S a_section, S a_key) {
        auto ini = LoadIni(a_path);
        const auto value = ini ? ini->Get(a_section, a_key) : std::nullopt;
        const auto number = value ? pure::ParseNumber(*value) : std::nullopt;
        return number ? static_cast<float>(*number) : std::numeric_limits<float>::quiet_NaN();
    });
    vm.BindNativeMethod(kScript, "ReadINIStringFromFile", +[](Global, S a_path, S a_section, S a_key) {
        auto ini = LoadIni(a_path);
        return ini ? ini->Get(a_section, a_key).value_or(S()) : S();
    });
    vm.BindNativeMethod(kScript, "ReadINISectionsFromFile", +[](Global, S a_path) {
        std::vector<std::string> names;
        if (const auto ini = LoadIni(a_path)) {
            for (const auto& section : ini->sections) names.push_back(section.name);
        }
        return NewArray(Strings(names));
    });
    vm.BindNativeMethod(kScript, "ReadINISectionKeysFromFile", +[](Global, S a_path, S a_section) {
        std::vector<std::string> names;
        if (auto ini = LoadIni(a_path)) {
            if (const auto* section = ini->Find(a_section)) {
                for (const auto& [key, value] : section->keys) names.push_back(key);
            }
        }
        return NewArray(Strings(names));
    });
    vm.BindNativeMethod(kScript, "GetFileTime", +[](Global, S a_path, std::int32_t a_which) {
        ArrayID id = 0;
        const auto time = FileTime(a_path, a_which);
        nvse::WithArrays([&](nvse::pure::ArrayStore& store) {
            id = store.Create(ArrayKind::kStringMap);
            if (!time) return;
            store.Set(id, Key{ S("Year") }, std::format("{}", time->wYear));
            store.Set(id, Key{ S("Month") }, std::format("{:02}", time->wMonth));
            store.Set(id, Key{ S("Day") }, std::format("{:02}", time->wDay));
            store.Set(id, Key{ S("Hour") }, std::format("{:02}", time->wHour));
            store.Set(id, Key{ S("Minute") }, std::format("{:02}", time->wMinute));
        });
        return id;
    });
    vm.BindNativeMethod(kScript, "GetFileTimeSTR", +[](Global, S a_path, std::int32_t a_which, std::int32_t a_mode) {
        const auto t = FileTime(a_path, a_which);
        return t ? pure::FileTimeText(t->wYear, t->wMonth, t->wDay, t->wHour, t->wMinute, a_mode) : S();
    });

    // System
    vm.BindNativeMethod(kScript, "StringToClipboard", +[](Global, S a_text) {
        if (!OpenClipboard(nullptr)) return;
        EmptyClipboard();
        if (auto memory = GlobalAlloc(GMEM_MOVEABLE, a_text.size() + 1)) {
            std::memcpy(GlobalLock(memory), a_text.c_str(), a_text.size() + 1);
            GlobalUnlock(memory);
            if (!SetClipboardData(CF_TEXT, memory)) GlobalFree(memory);
        }
        CloseClipboard();
    });
    vm.BindNativeMethod(kScript, "ClipboardToString", +[](Global) {
        S out;
        if (!OpenClipboard(nullptr)) return out;
        if (auto memory = GetClipboardData(CF_TEXT)) {
            if (const auto* text = static_cast<const char*>(GlobalLock(memory))) out = text;
            GlobalUnlock(memory);
        }
        CloseClipboard();
        return out;
    });
    vm.BindNativeMethod(kScript, "IsProgramRunning", +[](Global, S a_exe) {
        const auto wanted = ScriptPath(a_exe);
        if (!wanted) return false;
        const auto snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot == INVALID_HANDLE_VALUE) return false;
        PROCESSENTRY32W entry{ .dwSize = sizeof(PROCESSENTRY32W) };
        bool found = false;
        for (bool more = Process32FirstW(snapshot, &entry); more && !found; more = Process32NextW(snapshot, &entry)) {
            found = _wcsicmp(entry.szExeFile, wanted->c_str()) == 0;
        }
        CloseHandle(snapshot);
        return found;
    });
    vm.BindNativeMethod(kScript, "GetMousePosition", +[](Global) {
        POINT p{};
        return GetCursorPos(&p) ? std::vector<float>{ static_cast<float>(p.x), static_cast<float>(p.y) } : std::vector<float>{};
    });
    vm.BindNativeMethod(kScript, "DumpLoadOrder", +[](Global) {
        spdlog::info("---Load order---");
        for (std::int32_t i = 0; const auto* file = NthFile(i); ++i) spdlog::info("{:02X} ({}):{}", i, i, file->filename);
        spdlog::info("---Load order end---");
    });
    vm.BindNativeMethod(kScript, "GetModTraitSTR", +[](Global, std::int32_t a_index, std::int32_t a_trait) {
        const auto* file = NthFile(a_index);
        if (!file) return S();
        return S(a_trait == 0 ? file->createdBy.c_str() : a_trait == 1 ? file->summary.c_str() : "");
    });

    // Math
    vm.BindNativeMethod(kScript, "GetHeadingAngleBetweenPoints", +[](Global, float x, float y, float dir, float tx, float ty) { return pure::HeadingAngle(x, y, dir, tx, ty); });
    vm.BindNativeMethod(kScript, "GetHeadingAngleAlt", +[](Global, float x, float y, float dir, RE::TESObjectREFR* a_target) {
        if (!a_target) return 0.0f;
        const auto at = a_target->GetPosition();
        return pure::HeadingAngle(x, y, dir, at.x, at.y);
    });

    // Actors
    vm.BindNativeMethod(kScript, "FindClosestActor", +[](Global, float x, float y, float z, bool a_dead, bool a_teammates, float a_max) {
        return Closest({ x, y, z }, a_dead, a_teammates, a_max, nullptr);
    });
    vm.BindNativeMethod(kScript, "FindRandomActor", +[](Global, float x, float y, float z, bool a_dead, bool a_teammates, float a_max) {
        return AnyOf({ x, y, z }, a_dead, a_teammates, a_max, nullptr);
    });
    vm.BindNativeMethod(kScript, "FindClosestActorFromRef", +[](Global, RE::TESObjectREFR* a_ref, bool a_dead, bool a_teammates, float a_max) -> RE::Actor* {
        return a_ref ? Closest(a_ref->GetPosition(), a_dead, a_teammates, a_max, a_ref->As<RE::Actor>()) : nullptr;
    });
    vm.BindNativeMethod(kScript, "FindRandomActorFromRef", +[](Global, RE::TESObjectREFR* a_ref, bool a_dead, bool a_teammates, float a_max) -> RE::Actor* {
        return a_ref ? AnyOf(a_ref->GetPosition(), a_dead, a_teammates, a_max, a_ref->As<RE::Actor>()) : nullptr;
    });

    // array_var (the Fusion:NVSE store)
    vm.BindNativeMethod(kScript, "Ar_GetRandomKey", +[](Global, ArrayID a_array) {
        std::int32_t size = 0;
        nvse::WithArrays([&](nvse::pure::ArrayStore& store) { size = store.Size(a_array); });
        return size > 0 ? std::uniform_int_distribution<std::int32_t>(0, size - 1)(Random()) : 0;
    });
    vm.BindNativeMethod(kScript, "Ar_GetRandomKeyMap", +[](Global, ArrayID a_array) {
        S out;
        nvse::WithArrays([&](nvse::pure::ArrayStore& store) {
            const auto* a = store.Get(a_array);
            if (!a || a->items.empty()) return;
            auto it = a->items.begin();
            std::advance(it, std::uniform_int_distribution<std::size_t>(0, a->items.size() - 1)(Random()));
            out = KeyText(it->first);
        });
        return out;
    });
    vm.BindNativeMethod(kScript, "Ar_HasInvalidRefs", +[](Global, ArrayID a_array, std::int32_t a_nested) {
        bool invalid = false;
        nvse::WithArrays([&](nvse::pure::ArrayStore& store) {
            auto id = a_array;
            if (a_nested >= 0) {
                const auto* inner = store.At(a_array, Key{ static_cast<double>(a_nested) });
                const auto* ref = inner ? std::get_if<nvse::pure::ArrayRef>(inner) : nullptr;
                if (!ref) return;
                id = ref->id;
            }
            if (const auto* a = store.Get(id)) {
                invalid = std::ranges::any_of(a->items, [](const auto& item) {
                    const auto* form = std::get_if<FormRef>(&item.second);
                    return form && !RE::TESForm::GetFormByID(form->id);
                });
            }
        });
        return invalid;
    });
    vm.BindNativeMethod(kScript, "Ar_SetFloatsFrom", +[](Global, ArrayID a_array) {
        std::vector<float> out;
        nvse::WithArrays([&](nvse::pure::ArrayStore& store) {
            if (const auto* a = store.Get(a_array)) {
                for (const auto& [key, value] : a->items) {
                    if (out.size() == 10) break;
                    const auto* number = std::get_if<double>(&value);
                    out.push_back(number ? static_cast<float>(*number) : 0.0f);
                }
            }
        });
        return out;
    });

    spdlog::info("Fusion:SUP natives bound");
    return true;
}
}
