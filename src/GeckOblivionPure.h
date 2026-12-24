#pragma once

// Host-testable parts of Fusion:Geck's Oblivion natives (src/GeckOblivion.cpp).
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace fusionpapyrus::geck::oblivion::pure {
// TES4 keeps one bounty that every guard knows; FO4 keeps crime gold per crime faction. The Oblivion natives write the
// same value to every crime faction, so the bounty is the largest of them.
inline std::uint32_t Bounty(std::span<const std::uint32_t> a_perFaction)
{
    std::uint32_t bounty = 0;
    for (const auto gold : a_perFaction) bounty = gold > bounty ? gold : bounty;
    return bounty;
}

// The crime faction GoToJail sends the player to: the one with the largest bounty, the first on a tie.
inline std::optional<std::size_t> JailFaction(std::span<const std::uint32_t> a_perFaction)
{
    std::optional<std::size_t> jail;
    for (std::size_t i = 0; i < a_perFaction.size(); ++i) {
        if (a_perFaction[i] > 0 && (!jail || a_perFaction[i] > a_perFaction[*jail])) jail = i;
    }
    return jail;
}

// Where the player stood when going through a door into another worldspace (an Oblivion gate on the way in).
struct GateEntry {
    std::uint32_t door{};
    float x{}, y{}, z{}, angleZ{};
};

// ---- Say: the length of a spoken line --------------------------------------------------------------------------

// A response's voice path (Data\Sound\Voice\<plugin>\<voice type>\<file>.<ext>, TESResponse::GetAudioFullPath) from its
// "sound\" part on, up to the extension's dot, as BSResource::PrepareName hands it to the audio manager. Empty without one.
inline std::string VoiceStem(std::string_view a_path)
{
    std::string lower(a_path);
    std::ranges::transform(lower, lower.begin(), [](char a_c) { return a_c >= 'A' && a_c <= 'Z' ? static_cast<char>(a_c + 32) : a_c; });
    const auto from = lower.find("sound\\");
    const auto dot = a_path.rfind('.');
    if (from == std::string::npos || dot == std::string_view::npos || dot < from) return {};
    return std::string(a_path.substr(from, dot + 1 - from));
}

struct VoiceFile {
    std::uint32_t milliseconds{};
    bool lip{};
};

namespace detail {
inline std::uint32_t Read(std::span<const std::byte> a_bytes, std::size_t a_at, std::size_t a_size)
{
    std::uint32_t value = 0;
    for (std::size_t i = 0; i < a_size; ++i) value |= std::to_integer<std::uint32_t>(a_bytes[a_at + i]) << (8 * i);
    return value;
}

inline bool IsTag(std::span<const std::byte> a_bytes, std::size_t a_at, std::string_view a_tag)
{
    for (std::size_t i = 0; i < a_tag.size(); ++i) {
        if (std::to_integer<char>(a_bytes[a_at + i]) != a_tag[i]) return false;
    }
    return true;
}
}

// A voice file's length as FO4 computes it (BSXAudio2DataSrc::GetDurationMS): PCM frames = data size / block align, xWMA
// frames = 8 x the last dpds entry / (channels x bits per sample), ms = (float)(1000 / rate) x frames; other formats 0.
// A .fuz is "FUZE", version, lip size, the lip data, then the xWMA.
inline VoiceFile ParseVoiceFile(std::span<const std::byte> a_file)
{
    VoiceFile voice;
    std::size_t at = 0;
    if (a_file.size() >= 12 && detail::IsTag(a_file, 0, "FUZE")) {
        const auto lip = detail::Read(a_file, 8, 4);
        voice.lip = lip > 0;
        at = 12 + static_cast<std::size_t>(lip);
    }
    if (at + 12 > a_file.size() || !detail::IsTag(a_file, at, "RIFF")) return voice;
    std::uint32_t format = 0, channels = 0, rate = 0, blockAlign = 0, bits = 0, dataSize = 0, decoded = 0;
    for (at += 12; at + 8 <= a_file.size();) {
        const std::size_t size = detail::Read(a_file, at + 4, 4);
        const auto body = at + 8;
        const bool whole = body + size <= a_file.size();
        if (detail::IsTag(a_file, at, "fmt ") && size >= 16 && whole) {
            format = detail::Read(a_file, body, 2);
            channels = detail::Read(a_file, body + 2, 2);
            rate = detail::Read(a_file, body + 4, 4);
            blockAlign = detail::Read(a_file, body + 12, 2);
            bits = detail::Read(a_file, body + 14, 2);
        } else if (detail::IsTag(a_file, at, "dpds") && size >= 4 && whole) {
            decoded = detail::Read(a_file, body + (size / 4 - 1) * 4, 4);
        } else if (detail::IsTag(a_file, at, "data")) {
            dataSize = static_cast<std::uint32_t>(size);
        }
        at = body + size + (size & 1);
    }
    std::uint64_t frames = 0;
    if (format == 1 && blockAlign) frames = dataSize / blockAlign;
    else if (format == 0x161 && channels && bits) frames = 8ull * decoded / (channels * bits);
    if (rate) voice.milliseconds = static_cast<std::uint32_t>(1000.0F / static_cast<float>(rate) * static_cast<float>(frames));
    return voice;
}

// An actor's voice timer for one response (Actor::UpdateSoundCallBack): the audio, plus fSpeechDelay when a lip animation
// plays (Actor::SpeakSoundFunction sets it); without audio, max(20, text length) x fAIDefaultSpeechMult.
inline float ActorResponseSeconds(std::uint32_t a_milliseconds, bool a_lip, std::size_t a_textLength, float a_speechDelay, float a_speechMult)
{
    if (a_milliseconds == 0) return static_cast<float>(std::max<std::size_t>(20, a_textLength)) * a_speechMult;
    return static_cast<float>(a_milliseconds) * 0.001F + (a_lip ? a_speechDelay : 0.0F);
}

// Any other reference's (TESObjectREFR::UpdateSoundCallBack): the audio plus fGameplayVoiceFilePadding, at least 4 s.
inline float ReferenceResponseSeconds(std::uint32_t a_milliseconds, float a_padding)
{
    const float audio = static_cast<float>(a_milliseconds) * 0.001F;
    return audio > 0.0F ? std::max(4.0F, audio + a_padding) : 4.0F;
}
}
