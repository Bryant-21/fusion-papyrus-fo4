#pragma once
// JSON NVSE's ReadFromJSON over the array_var store: objects become StringMaps, lists Arrays; strings and numbers are
// elements, true and false 1 and 0, null an empty element. Game-free (host tests).
#include "NVSEPure.h"

#include <nlohmann/json.hpp>

namespace fusionpapyrus::nvse::pure {
inline Element JsonElement(ArrayStore& a_store, const nlohmann::json& a_value, int a_depth = 0)
{
    if (a_value.is_object() || a_value.is_array()) {
        if (a_depth > 64) return {};
        const auto id = a_store.Create(a_value.is_object() ? ArrayKind::kStringMap : ArrayKind::kArray);
        double index = 0;
        for (auto it = a_value.begin(); it != a_value.end(); ++it) {
            const Key key = a_value.is_object() ? Key{ it.key() } : Key{ index++ };
            a_store.Set(id, key, JsonElement(a_store, *it, a_depth + 1));
        }
        return ArrayRef{ id };
    }
    if (a_value.is_string()) return a_value.get<std::string>();
    if (a_value.is_boolean()) return a_value.get<bool>() ? 1.0 : 0.0;
    if (a_value.is_number()) return a_value.get<double>();
    return {};
}

// The array at a JSON pointer ("" the root) of the text; 0 when it does not parse or the value there is not an object
// or a list.
inline ArrayID JsonArray(ArrayStore& a_store, std::string_view a_text, const std::string& a_pointer)
{
    const auto document = nlohmann::json::parse(a_text, nullptr, false);
    if (document.is_discarded()) return 0;
    const nlohmann::json* value = &document;
    if (!a_pointer.empty()) {
        try {
            value = &document.at(nlohmann::json::json_pointer(a_pointer));
        } catch (const nlohmann::json::exception&) {
            return 0;
        }
    }
    const auto element = JsonElement(a_store, *value);
    const auto* array = std::get_if<ArrayRef>(&element);
    return array ? array->id : 0;
}

// xNVSE's box operator `&array`: a StringMap whose "value" is the array (`*boxed` reads it back).
inline ArrayID Box(ArrayStore& a_store, ArrayID a_array)
{
    if (!a_store.Get(a_array)) return 0;
    const auto id = a_store.Create(ArrayKind::kStringMap);
    a_store.Set(id, Key{ std::string("value") }, ArrayRef{ a_array });
    return id;
}
}
