#pragma once

// Game-free parts of Fusion:JIP's NIF natives (src/JIPNif.cpp): block paths, the target strings of InsertNode and
// AttachModel, and the per-form edit store. Behaviour follows JIP LN NVSE's documented semantics; the code is our own.
//
// Every successful edit is recorded per form (a reference, or a base form for InsertNode/AttachModel) and replayed,
// in record order, whenever that reference's 3D or equipment loads: FO4 reloads 3D where FNV does not. Like JIP's,
// the edits are session-only (not saved); the mods apply them again after a load.
#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <span>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "JIPNifBones.h"
#include "JIPNifCreatureBones.h"

namespace fusionpapyrus::jip::nif::pure {

// Which of the player's two 3D models; other references have one model and ignore it.
enum class Model : std::uint8_t { kThird = 0, kFirst = 1, kBoth = 2 };

// JIP's pcModel argument: 1 = third-person model, 2 = first-person model; anything else = the model of the view
// the player is in (FNV's player GetNiNode), which the caller resolves.
inline std::optional<Model> PCModel(std::int32_t a_pcModel)
{
    if (a_pcModel == 1) return Model::kThird;
    if (a_pcModel == 2) return Model::kFirst;
    return std::nullopt;
}

inline char Lower(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; }

// Block names compare like BSFixedString: ASCII case-insensitive.
inline bool IEquals(std::string_view a, std::string_view b)
{
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) { return Lower(x) == Lower(y); });
}

// "Weapon\##Clip": the block is the last segment; the others are ancestors, outermost first, at any depth.
struct BlockPath {
    std::vector<std::string> ancestors;
    std::string name;
};

inline BlockPath ParsePath(std::string_view a_path)
{
    BlockPath out;
    std::size_t start = 0;
    for (;;) {
        const auto end = a_path.find('\\', start);
        const auto segment = a_path.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);
        if (end == std::string_view::npos) {
            out.name = segment;
            return out;
        }
        if (!segment.empty()) out.ancestors.emplace_back(segment);
        start = end + 1;
    }
}

// a_chain: the candidate's ancestor names from its parent up to the root.
inline bool MatchesAncestors(const BlockPath& a_path, const std::vector<std::string_view>& a_chain)
{
    auto left = a_path.ancestors.size();
    for (const auto name : a_chain) {
        if (left && IEquals(name, a_path.ancestors[left - 1])) --left;
    }
    return left == 0;
}

// FNV skeleton bone -> FO4 bone (the porting tool's retarget table), for names a converted script still uses.
inline std::optional<std::string_view> Fo4Bone(std::string_view a_fnv, std::span<const BonePair> a_bones = kFnvToFo4Bones)
{
    for (const auto& [fnv, fo4] : a_bones) {
        if (IEquals(fnv, a_fnv)) return fo4;
    }
    return std::nullopt;
}

// The path with every FNV bone segment renamed to its FO4 bone, or nullopt when no segment is an FNV bone.
inline std::optional<std::string> Fo4Path(std::string_view a_path, std::span<const BonePair> a_bones = kFnvToFo4Bones)
{
    std::string out;
    bool changed = false;
    std::size_t start = 0;
    for (;;) {
        const auto end = a_path.find('\\', start);
        const auto segment = a_path.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);
        const auto bone = Fo4Bone(segment, a_bones);
        changed |= bone.has_value();
        out += bone ? *bone : segment;
        if (end == std::string_view::npos) break;
        out += '\\';
        start = end + 1;
    }
    if (!changed) return std::nullopt;
    return out;
}

// The creature or robot table whose FO4 bones the loaded skeleton has most of (a_names: every node name in it), or
// nullptr when it has none: converted creatures carry their FO4 skeleton, so the skeleton picks the FNV remap.
inline const BoneTable* ChooseCreatureTable(const std::vector<std::string_view>& a_names)
{
    std::unordered_set<std::string> present;
    for (const auto name : a_names) {
        std::string lower(name);
        for (auto& c : lower) c = Lower(c);
        present.insert(std::move(lower));
    }
    const BoneTable* best = nullptr;
    std::size_t bestScore = 0;
    for (const auto& table : kCreatureBoneTables) {
        std::unordered_set<std::string> hit;
        for (const auto& [fnv, fo4] : table.bones) {
            std::string lower(fo4);
            for (auto& c : lower) c = Lower(c);
            if (present.contains(lower)) hit.insert(std::move(lower));
        }
        if (hit.size() > bestScore) {
            best = &table;
            bestScore = hit.size();
        }
    }
    return best;
}

// InsertNode's "Target|NewName"; a '^' before the new name inserts it as the target's parent.
struct InsertSpec {
    std::string target;
    std::string name;
    bool asParent{};
};

inline std::optional<InsertSpec> ParseInsert(std::string_view a_text)
{
    const auto bar = a_text.find('|');
    if (bar == std::string_view::npos) return std::nullopt;
    InsertSpec out{ std::string(a_text.substr(0, bar)), std::string(a_text.substr(bar + 1)) };
    if (!out.name.empty() && out.name.front() == '^') {
        out.asParent = true;
        out.name.erase(0, 1);
    }
    if (out.name.empty() || (out.asParent && out.target.empty())) return std::nullopt;
    return out;
}

// AttachModel's "Target|path.nif" or "Target|*Suffix*path.nif" (suffix at most 15 characters, appended to every
// attached block's name). The path is relative to Data\Meshes; a leading "meshes\" is dropped.
struct AttachSpec {
    std::string target;
    std::string suffix;
    std::string path;
};

inline std::optional<AttachSpec> ParseAttach(std::string_view a_text)
{
    const auto bar = a_text.find('|');
    if (bar == std::string_view::npos) return std::nullopt;
    AttachSpec out{ std::string(a_text.substr(0, bar)) };
    auto rest = a_text.substr(bar + 1);
    if (!rest.empty() && rest.front() == '*') {
        const auto close = rest.find('*', 1);
        if (close == std::string_view::npos || close - 1 > 15) return std::nullopt;
        out.suffix = rest.substr(1, close - 1);
        rest = rest.substr(close + 1);
    }
    std::string path(rest);
    std::ranges::replace(path, '/', '\\');
    while (!path.empty() && path.front() == '\\') path.erase(0, 1);
    if (path.size() > 7 && IEquals(std::string_view(path).substr(0, 7), "meshes\\")) path.erase(0, 7);
    if (path.empty()) return std::nullopt;
    out.path = std::move(path);
    return out;
}

// ---------------------------------------------------------------------------------------------------------
// Edit store
// ---------------------------------------------------------------------------------------------------------

enum class Op : std::uint8_t { kTranslate, kRotate, kScale, kFlag, kInsert, kAttach, kRename, kRemove };

// block: the block path (InsertNode/AttachModel: the target). Per op:
//   kTranslate v[0..2] local translation | kRotate v[0..8] local rotation rows | kScale v[0] | kFlag i = bit, on = set
//   kInsert arg = new node, on = as parent | kAttach arg = model path, arg2 = suffix | kRename arg = new name | kRemove
// Transforms are stored as the resulting local values, so a replay is idempotent.
struct Edit {
    Op op{};
    Model model{};
    std::string block;
    std::string arg;
    std::string arg2;
    std::int32_t i{};
    bool on{};
    std::array<float, 9> v{};
};

// Two edits share a slot when the later one supersedes the earlier.
inline bool SameSlot(const Edit& a, const Edit& b)
{
    if (a.op != b.op || a.model != b.model || !IEquals(a.block, b.block)) return false;
    switch (a.op) {
    case Op::kFlag: return a.i == b.i;
    case Op::kInsert:
    case Op::kRename: return IEquals(a.arg, b.arg);
    case Op::kAttach: return IEquals(a.arg, b.arg) && a.arg2 == b.arg2;
    default: return true;
    }
}

struct EditStore {
    std::map<std::uint32_t, std::vector<Edit>> forms;

    // The newest edit replaces its slot and moves to the end, so a replay sees edits in the order they last happened.
    void Record(std::uint32_t a_form, Edit a_edit)
    {
        if (!a_form) return;
        auto& list = forms[a_form];
        std::erase_if(list, [&](const Edit& e) { return SameSlot(e, a_edit); });
        list.push_back(std::move(a_edit));
    }

    bool Forget(std::uint32_t a_form, const Edit& a_slot)
    {
        const auto it = forms.find(a_form);
        if (it == forms.end()) return false;
        const auto erased = std::erase_if(it->second, [&](const Edit& e) { return SameSlot(e, a_slot); });
        if (it->second.empty()) forms.erase(it);
        return erased != 0;
    }

    bool Has(std::uint32_t a_form) const { return a_form && forms.contains(a_form); }

    // A reference's replay: its base form's edits first (they build the model), then its own.
    std::vector<Edit> Replay(std::uint32_t a_base, std::uint32_t a_ref) const
    {
        std::vector<Edit> out;
        for (const auto id : { a_base, a_ref }) {
            if (const auto it = forms.find(id); id && it != forms.end()) out.insert(out.end(), it->second.begin(), it->second.end());
        }
        return out;
    }
};
}
