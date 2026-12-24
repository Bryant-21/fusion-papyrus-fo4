#include "pch.h"

#include "Json.h"
#include "JsonPapyrus.h"

namespace fusionpapyrus::json {
namespace {
using Global = std::monostate;
using RE::TESForm;

Documents& Docs()
{
    static Documents docs{"Data"};  // relative to the game folder, so MO2's virtual Data folder applies
    return docs;
}

TESForm* ToForm(const json& j)
{
    const auto* text = j.get_ptr<const std::string*>();
    const auto parsed = text ? ParseForm(*text) : std::nullopt;
    auto* data = RE::TESDataHandler::GetSingleton();
    const auto* file = parsed && data ? data->LookupModByName(parsed->plugin) : nullptr;
    if (!file || file->GetCompileIndex() == 0xFF) return nullptr;
    const auto id = file->IsLight()
        ? (0xFEu << 24) | (static_cast<std::uint32_t>(file->GetSmallFileCompileIndex()) << 12) | (parsed->localID & 0xFFF)
        : (static_cast<std::uint32_t>(file->GetCompileIndex()) << 24) | (parsed->localID & 0xFFFFFF);
    return TESForm::GetFormByID(id);
}

// None is JSON null; a form without a source plugin (created in game) has no portable name.
std::optional<json> FromForm(TESForm* form)
{
    if (!form) return json(nullptr);
    const auto* file = form->GetFile(0);
    if (!file || (form->GetFormID() >> 24) == 0xFF) return std::nullopt;
    const auto id = form->GetFormID() & (file->IsLight() ? 0xFFFu : 0xFFFFFFu);
    return json(FormatForm(file->GetFilename(), id));
}

template <class T>
struct Papyrus;

template <>
struct Papyrus<std::int32_t> {
    static constexpr auto kName = "Int";
    static std::optional<json> To(std::int32_t v) { return json(v); }
    static std::int32_t From(const json& j, std::int32_t def = 0)
    {
        if (j.is_number_integer()) return static_cast<std::int32_t>(j.get<std::int64_t>());
        if (j.is_number_float()) return static_cast<std::int32_t>(j.get<double>());
        if (j.is_boolean()) return j.get<bool>() ? 1 : 0;
        return def;
    }
};

template <>
struct Papyrus<float> {
    static constexpr auto kName = "Float";
    static std::optional<json> To(float v) { return json(v); }
    static float From(const json& j, float def = 0.0f) { return j.is_number() ? j.get<float>() : def; }
};

template <>
struct Papyrus<std::string> {
    static constexpr auto kName = "String";
    static std::optional<json> To(std::string v) { return json(std::move(v)); }
    static std::string From(const json& j, std::string def = {}) { return j.is_string() ? j.get<std::string>() : def; }
};

template <>
struct Papyrus<bool> {
    static constexpr auto kName = "Bool";
    static std::optional<json> To(bool v) { return json(v); }
    static bool From(const json& j, bool def = false)
    {
        if (j.is_boolean()) return j.get<bool>();
        if (j.is_number()) return j.get<double>() != 0.0;
        return def;
    }
};

template <>
struct Papyrus<TESForm*> {
    static constexpr auto kName = "Form";
    static std::optional<json> To(TESForm* v) { return FromForm(v); }
    static TESForm* From(const json& j, TESForm* def = nullptr) { return j.is_string() ? ToForm(j) : def; }
};

template <class F>
auto AtPath(const std::string& file, const std::string& path, F&& f)
{
    return Docs().Read(file, [&](const json& root) {
        const auto parsed = ParsePath(path);
        return f(parsed ? Find(root, *parsed) : nullptr);
    });
}

bool SetPath(const std::string& file, const std::string& path, std::optional<json> value)
{
    if (!value) return false;
    return Docs().Write(file, [&](json& root) {
        const auto parsed = ParsePath(path);
        auto* node = parsed ? Create(root, *parsed) : nullptr;
        if (!node) return false;
        *node = std::move(*value);
        return true;
    }).value_or(false);
}

template <class T, bool Arrays = true>
void BindTyped(RE::BSScript::IVirtualMachine& vm)
{
    using P = Papyrus<T>;
    const std::string n = P::kName;
    const auto bind = [&](const std::string& name, auto fn) { vm.BindNativeMethod(kScript, name, fn, true, false); };

    bind("Get" + n, +[](Global, std::string file, std::string path, T def) {
        auto out = AtPath(file, path, [&](const json* node) { return node ? P::From(*node, def) : def; });
        return out ? std::move(*out) : def;
    });
    bind("Set" + n, +[](Global, std::string file, std::string path, T value) { return SetPath(file, path, P::To(std::move(value))); });
    if constexpr (Arrays) {
        bind("Get" + n + "Array", +[](Global, std::string file, std::string path) {
            return AtPath(file, path, [](const json* node) {
                std::vector<T> out;
                if (node && node->is_array())
                    for (const auto& item : *node) out.push_back(P::From(item));
                return out;
            }).value_or(std::vector<T>{});
        });
        bind("Set" + n + "Array", +[](Global, std::string file, std::string path, std::vector<T> values) {
            json array = json::array();
            for (auto& v : values) {
                auto item = P::To(std::move(v));
                if (!item) return false;
                array.push_back(std::move(*item));
            }
            return SetPath(file, path, std::move(array));
        });
    }
}

// GetType values.
std::int32_t TypeOf(const json* node)
{
    if (!node) return 0;
    switch (node->type()) {
    case json::value_t::null: return 1;
    case json::value_t::boolean: return 2;
    case json::value_t::number_integer:
    case json::value_t::number_unsigned: return 3;
    case json::value_t::number_float: return 4;
    case json::value_t::string: return 5;
    case json::value_t::array: return 6;
    case json::value_t::object: return 7;
    default: return 0;
    }
}
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    auto& vm = *a_vm;
    BindTyped<std::int32_t>(vm);
    BindTyped<float>(vm);
    BindTyped<std::string>(vm);
    BindTyped<TESForm*>(vm);
    BindTyped<bool, false>(vm);

    const auto bind = [&](std::string_view name, auto fn) { vm.BindNativeMethod(kScript, name, fn, true, false); };
    bind("Load", +[](Global, std::string file) { return Docs().Load(file); });
    bind("Save", +[](Global, std::string file) { return Docs().Save(file); });
    bind("Unload", +[](Global, std::string file, bool save) { Docs().Unload(file, save); });
    bind("GetErrors", +[](Global, std::string file) { return Docs().Errors(file); });
    bind("FileExists", +[](Global, std::string file) { return Docs().Exists(file); });
    bind("HasPath", +[](Global, std::string file, std::string path) {
        return AtPath(file, path, [](const json* node) { return node != nullptr; }).value_or(false);
    });
    bind("GetType", +[](Global, std::string file, std::string path) { return AtPath(file, path, TypeOf).value_or(0); });
    bind("Count", +[](Global, std::string file, std::string path) {
        return AtPath(file, path, [](const json* node) {
            return node && (node->is_array() || node->is_object()) ? static_cast<std::int32_t>(node->size()) : 0;
        }).value_or(0);
    });
    bind("GetKeys", +[](Global, std::string file, std::string path) {
        return AtPath(file, path, [](const json* node) {
            std::vector<std::string> keys;
            if (node && node->is_object())
                for (const auto& item : node->items()) keys.push_back(item.key());
            return keys;
        }).value_or(std::vector<std::string>{});
    });
    bind("RemovePath", +[](Global, std::string file, std::string path) {
        return Docs().Write(file, [&](json& root) {
            const auto parsed = ParsePath(path);
            return parsed && Erase(root, *parsed);
        }).value_or(false);
    });
    return true;
}
}
