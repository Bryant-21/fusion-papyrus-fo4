#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

namespace fusionpapyrus {
// A file name from a script, nothing when it has no valid reading. path(narrow) throws on a name the code page cannot
// read. The code page still comes before UTF-8: files saved under such a name so far carry that reading.
inline std::optional<std::filesystem::path> ScriptPath(std::string_view a_name)
{
    try {
        return std::filesystem::path(a_name);
    } catch (const std::system_error&) {
    }
    try {
        return std::filesystem::path(std::u8string(a_name.begin(), a_name.end()));
    } catch (const std::system_error&) {
        return std::nullopt;
    }
}
}
