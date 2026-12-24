#pragma once

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <F4SE/F4SE.h>
#include <RE/Fallout.h>
#include "fusionframework/PapyrusCompat.h"

// CommonLib gives RE::Actor and RE::BGSScene no TYPE_ID, so they inherit ObjectReference's/Form's and the VM rejects
// natives whose scripts declare Actor/Scene ("does not match existing signature").
namespace RE::BSScript
{
    template <>
    [[nodiscard]] constexpr std::uint32_t GetVMTypeID<Actor>() noexcept { return static_cast<std::uint32_t>(ENUM_TYPE_ID::kActor); }
    template <>
    [[nodiscard]] constexpr std::uint32_t GetVMTypeID<BGSScene>() noexcept { return static_cast<std::uint32_t>(ENUM_TYPE_ID::kScene); }
}
#include <spdlog/spdlog.h>
#include "PapyrusPack.h"
#include <REL/Relocation.h>

#include <Windows.h>

#include <algorithm>
#include <map>
#include <mutex>
#include <set>
#include <unordered_map>
#include <cstdint>
#include <ctime>
#include <string>
#include <string_view>
#include <vector>
