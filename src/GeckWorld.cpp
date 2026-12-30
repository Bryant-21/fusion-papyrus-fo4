#include "pch.h"

#include "GameIDs.h"
#include "Geck.h"
#include "GeckWorld.h"
#include "GeckWorldPure.h"

#include "fusionframework/CoSave.h"
#include "fusionframework/Hooks.h"

#include <atomic>
#include <format>
#include <mutex>
#include <optional>
#include <unordered_set>
#include <vector>

// Bound non-tasklet: the natives run on the main thread, as the engine's own texture and navmesh changes do.
namespace fusionpapyrus::geck::world {
namespace {
using Global = std::monostate;
constexpr std::uint32_t kRecordVersion = 1;
constexpr std::uint32_t kTextureSwapRecord = 'TXSW';
constexpr std::uint32_t kNavMeshRecord = 'NAVD';

// ---- SwapTextureOnRef --------------------------------------------------------------------------------------------

bool StartsWith(std::string_view text, std::string_view prefix)
{
    return text.size() >= prefix.size() && _strnicmp(text.data(), prefix.data(), prefix.size()) == 0;
}

// FNV paths are relative to textures\ without the extension; keep the slot's own prefix convention. A converted mesh's
// textures are in a folder named after their game, which the script's path lacks.
std::string TexturePath(std::string_view current, std::string_view texture)
{
    constexpr std::string_view kTextures = "textures\\";
    const bool prefixed = StartsWith(current, kTextures);
    if (prefixed) current.remove_prefix(kTextures.size());
    if (StartsWith(texture, kTextures)) texture.remove_prefix(kTextures.size());
    std::string path{ texture };
    // The material files write "fnv/", scripts and models "fnv\\".
    const auto inFolder = [](std::string_view text, std::string_view game) {
        return StartsWith(text, game) && text.size() > game.size() && (text[game.size()] == '\\' || text[game.size()] == '/');
    };
    for (const std::string_view game : { "fnv", "fo3" }) {
        if (inFolder(current, game) && !inFolder(texture, game)) path.insert(0, std::string{ game } + '\\');
    }
    if (prefixed) path.insert(0, kTextures);
    if (path.size() < 4 || _stricmp(path.c_str() + path.size() - 4, ".dds") != 0) path += ".dds";
    return path;
}

// Effect shaders (securitron face screens) have one base texture on the material, loaded through a texture set.
void SwapEffectTexture(RE::BSGeometry& shape, RE::BSEffectShaderProperty& property, std::string_view texture)
{
    property.SetMaterial(property.material, true);
    auto* material = static_cast<RE::BSEffectShaderMaterial*>(property.material);
    const RE::NiPointer<RE::BSShaderTextureSet> set{ RE::BSShaderTextureSet::CreateObject() };
    if (!set) return;
    const auto path = TexturePath(material->sourceTexturePath.c_str() ? material->sourceTexturePath.c_str() : "", texture);
    set->textureNames[0] = path;
    RE::NiPointer<RE::NiTexture> loaded;
    // MSVC lays overloaded virtuals out in reverse, so a plain GetTexture call reaches the prefetched-handle overload,
    // which reads the texture type as a pointer.
    using GetTextureFn = void (*)(RE::BSShaderTextureSet*, RE::BSShaderProperty::TextureTypeEnum, RE::NiPointer<RE::NiTexture>*, bool);
    constexpr std::size_t kGetTexture = 0x2B;
    (*reinterpret_cast<GetTextureFn**>(set.get()))[kGetTexture](set.get(), RE::BSShaderProperty::TextureTypeEnum::kBase, &loaded, true);
    if (!loaded) return;
    material->baseTexture = loaded;
    material->sourceTexturePath = path;
    RE::BSShaderUtil::ClearRenderPasses(&shape);
}

void SwapTextureOnShape(RE::BSGeometry& shape, std::uint32_t slot, std::string_view texture)
{
    auto* shader = shape.properties[1] ? netimmerse_cast<RE::BSShaderProperty*>(shape.properties[1].get()) : nullptr;
    if (!shader || !shader->material) return;
    if (auto* effect = netimmerse_cast<RE::BSEffectShaderProperty*>(shader)) {
        if (slot == 0) SwapEffectTexture(shape, *effect, texture);
        return;
    }
    auto* property = netimmerse_cast<RE::BSLightingShaderProperty*>(shader);
    if (!property) return;
    // A unique copy: the material is shared by every reference of the mesh.
    property->SetMaterial(property->material, true);
    auto* material = static_cast<RE::BSLightingShaderMaterialBase*>(property->material);
    const auto* old = material->textureSet ? netimmerse_cast<const RE::BSShaderTextureSet*>(material->textureSet.get()) : nullptr;
    auto* set = RE::BSShaderTextureSet::CreateObject();
    if (!set) return;
    for (std::uint32_t i = 0; old && i < std::size(set->textureNames); ++i) set->textureNames[i] = old->textureNames[i];
    const std::string_view current = old && old->textureNames[slot].c_str() ? old->textureNames[slot].c_str() : "";
    const auto path = TexturePath(current, texture);
    set->textureNames[slot] = path;
    material->textureSet.reset(set);
    material->OnLoadTextureSet(set);
    // The passes built for the old picture hold it in their recorded draw commands.
    RE::BSShaderUtil::ClearRenderPasses(&shape);
}

// Gamebryo names a split mesh's shapes "Block:0", so the script's whole text can be the shape's name.
void VisitShapes(RE::NiAVObject* object, std::string_view block, std::string_view fullName, bool partial, std::uint32_t slot, std::string_view texture)
{
    if (!object) return;
    if (auto* shape = object->IsGeometry()) {
        const std::string_view name = shape->GetName().c_str() ? shape->GetName().c_str() : "";
        if (partial ? name.find(block) != std::string_view::npos : name == block || name == fullName) SwapTextureOnShape(*shape, slot, texture);
    } else if (auto* node = object->IsNode()) {
        for (auto& child : node->children) VisitShapes(child.get(), block, fullName, partial, slot, texture);
    }
}

void ApplySwap(RE::NiAVObject* a_root, const pure::TextureSwap& a_swap)
{
    const auto target = pure::ParseSwapTarget(a_swap.block);
    VisitShapes(a_root, target.name, a_swap.block, target.partial, target.slot, a_swap.texture);
}

std::mutex textureSwapLock;
pure::TextureSwaps textureSwaps;
// Lets the Set3D detour skip the lock while no reference has a swap.
std::atomic<bool> anyTextureSwap{ false };

void Reapply(RE::TESObjectREFR& a_ref)
{
    std::vector<pure::TextureSwap> swaps;
    {
        const std::scoped_lock guard(textureSwapLock);
        const auto found = textureSwaps.find(a_ref.GetFormID());
        if (found == textureSwaps.end()) return;
        swaps = found->second;
    }
    auto* root = a_ref.Get3D();
    for (const auto& swap : swaps) ApplySwap(root, swap);
}

void QueueReapply(RE::TESObjectREFR& a_ref)
{
    F4SE::GetTaskInterface()->AddTask([handle = a_ref.GetHandle()] {
        if (const auto ref = handle.get()) Reapply(*ref);
    });
}

// Every 3D load builds the reference's shapes afresh from its model and sets them here (Actor::Set3D calls it too).
void (*originalSet3D)(RE::TESObjectREFR*, RE::NiAVObject*, bool){};

void Set3D(RE::TESObjectREFR* a_ref, RE::NiAVObject* a_object, bool a_queue3DTasks)
{
    originalSet3D(a_ref, a_object, a_queue3DTasks);
    if (!a_object || !anyTextureSwap.load()) return;
    {
        const std::scoped_lock guard(textureSwapLock);
        if (!textureSwaps.contains(a_ref->GetFormID())) return;
    }
    QueueReapply(*a_ref);
}

// GECK SwapTextureOnRef Ref "Block:Slot" "Texture". Kept per reference (co-save TXSW) and applied again whenever the
// reference's 3D loads.
void SwapTextureOnRef(Global, RE::TESObjectREFR* ref, RE::BSFixedString block, RE::BSFixedString texture)
{
    if (!ref || !block.c_str() || !texture.c_str()) return;
    pure::TextureSwap swap{ block.c_str(), texture.c_str() };
    if (pure::ParseSwapTarget(swap.block).slot >= static_cast<std::uint32_t>(RE::BSShaderProperty::TextureTypeEnum::kTotal)) return;
    ApplySwap(ref->Get3D(), swap);
    const std::scoped_lock guard(textureSwapLock);
    pure::RecordSwap(textureSwaps[ref->GetFormID()], std::move(swap));
    anyTextureSwap = true;
}

// ---- NavMesh -----------------------------------------------------------------------------------------------------

// GECK DisableNavMesh keeps actors off a navmesh. FO4 cuts navmesh links with BSNavmesh::DisablePortal (the obstacle
// cutter's call): every portal edge of the mesh is cut on both sides, so no path enters or leaves it. A cell load
// builds its NAVMs afresh and uncut, so the cuts are made again after every cell attach (cutting twice is harmless:
// the portal swap table is keyed by triangle and edge).
std::mutex navMeshLock;
std::unordered_set<RE::TESFormID> disabledNavMeshes;

std::unordered_set<RE::TESFormID> DisabledNavMeshes()
{
    const std::scoped_lock guard(navMeshLock);
    return disabledNavMeshes;
}

RE::NavMesh* LoadedNavMesh(RE::TESFormID id)
{
    auto* form = RE::TESForm::GetFormByID(id);
    return form && form->GetFormType() == RE::ENUM_FORM_ID::kNAVM ? static_cast<RE::NavMesh*>(form) : nullptr;
}

// Re-enabling leaves the portals into a mesh that is still disabled cut.
void SetNavMeshPortals(RE::NavMesh& navMesh, bool enable, const std::unordered_set<RE::TESFormID>& disabled)
{
    using PortalFn = bool (*)(RE::BSNavmesh*, std::uint16_t, std::int32_t);
    static REL::Relocation<PortalFn> disable{ ids::BSNavmeshDisablePortal };
    static REL::Relocation<PortalFn> reenable{ ids::BSNavmeshReenablePortal };
    const auto portal = enable ? reenable.get() : disable.get();
    auto& mesh = static_cast<RE::BSNavmesh&>(navMesh);
    for (std::uint32_t index = 0; index < mesh.triangles.size(); ++index) {
        const auto& triangle = mesh.triangles[index];
        for (std::int32_t edge = 0; edge < 3; ++edge) {
            // An edge flag means triangles[edge] indexes extraEdgeInfo instead of a neighbour in this mesh.
            if ((triangle.triangleFlags & (1u << edge)) == 0 || triangle.triangles[edge] >= mesh.extraEdgeInfo.size()) continue;
            const auto& info = mesh.extraEdgeInfo[triangle.triangles[edge]];
            if (info.type.get() != RE::EDGE_EXTRA_INFO_TYPE::kPortal) continue;
            if (enable && disabled.contains(info.portal.otherMeshID)) continue;
            portal(&mesh, static_cast<std::uint16_t>(index), edge);
            if (auto* other = LoadedNavMesh(info.portal.otherMeshID)) portal(other, info.portal.triangle, info.portal.edgeIndex);
        }
    }
}

// Covers a disabled mesh that loaded again and a neighbour that loaded next to a disabled mesh still in memory.
void CutDisabledNavMeshes()
{
    for (const auto id : DisabledNavMeshes()) {
        if (auto* mesh = LoadedNavMesh(id)) SetNavMeshPortals(*mesh, false, {});
    }
}

RE::NavMesh* NavMeshArgument(RE::TESForm* form, const char* function)
{
    if (form && form->GetFormType() == RE::ENUM_FORM_ID::kNAVM) return static_cast<RE::NavMesh*>(form);
    spdlog::warn("Fusion:Geck: {} {:08X} is not a NAVM", function, form ? form->GetFormID() : 0);
    return nullptr;
}

void DisableNavMesh(Global, RE::TESForm* form)
{
    auto* mesh = NavMeshArgument(form, "DisableNavMesh");
    if (!mesh) return;
    {
        const std::scoped_lock guard(navMeshLock);
        disabledNavMeshes.insert(mesh->GetFormID());
    }
    SetNavMeshPortals(*mesh, false, {});
}

void EnableNavMesh(Global, RE::TESForm* form)
{
    auto* mesh = NavMeshArgument(form, "EnableNavMesh");
    if (!mesh) return;
    {
        const std::scoped_lock guard(navMeshLock);
        if (!disabledNavMeshes.erase(mesh->GetFormID())) return;
    }
    SetNavMeshPortals(*mesh, true, DisabledNavMeshes());
}

class CellAttachSink final : public RE::BSTEventSink<RE::CellAttachDetachEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::CellAttachDetachEvent& a_event, RE::BSTEventSource<RE::CellAttachDetachEvent>*) override
    {
        if (a_event.type.get() == RE::CellAttachDetachEvent::EVENT_TYPE::kPostAttach) CutDisabledNavMeshes();
        return RE::BSEventNotifyControl::kContinue;
    }
};

// ---- Plumbing ----------------------------------------------------------------------------------------------------

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    vm.BindNativeMethod(kScript, "SwapTextureOnRef", SwapTextureOnRef, false, false);
    vm.BindNativeMethod(kScript, "DisableNavMesh", DisableNavMesh, false, false);
    vm.BindNativeMethod(kScript, "EnableNavMesh", EnableNavMesh, false, false);
    spdlog::info("Fusion:Geck world natives bound");
    return true;
}

void Revert()
{
    {
        const std::scoped_lock guard(textureSwapLock);
        textureSwaps.clear();
        anyTextureSwap = false;
    }
    std::unordered_set<RE::TESFormID> cut;
    {
        const std::scoped_lock guard(navMeshLock);
        cut.swap(disabledNavMeshes);
    }
    for (const auto id : cut) {
        if (auto* mesh = LoadedNavMesh(id)) SetNavMeshPortals(*mesh, true, {});
    }
}

void Save(const F4SE::SerializationInterface* a_serialization)
{
    {
        const std::scoped_lock guard(textureSwapLock);
        const auto bytes = pure::EncodeTextureSwaps(textureSwaps);
        if (!bytes.empty() && !a_serialization->WriteRecord(kTextureSwapRecord, kRecordVersion, bytes.data(), static_cast<std::uint32_t>(bytes.size()))) {
            spdlog::error("Fusion:Geck: texture swap co-save write failed");
        }
    }
    const auto ids = DisabledNavMeshes();
    const std::vector<RE::TESFormID> saved(ids.begin(), ids.end());
    if (!saved.empty() && !a_serialization->WriteRecord(kNavMeshRecord, kRecordVersion, saved.data(), static_cast<std::uint32_t>(saved.size() * sizeof(RE::TESFormID)))) {
        spdlog::error("Fusion:Geck: navmesh co-save write failed");
    }
}

template <class T>
std::optional<std::vector<T>> ReadArray(const F4SE::SerializationInterface* a_serialization, std::uint32_t a_version, std::uint32_t a_length, const char* a_what)
{
    if (a_version != kRecordVersion || a_length % sizeof(T) != 0) {
        spdlog::error("Fusion:Geck: {} record v{} ({} bytes) unreadable", a_what, a_version, a_length);
        return std::nullopt;
    }
    std::vector<T> values(a_length / sizeof(T));
    if (a_serialization->ReadRecordData(values.data(), a_length) != a_length) return std::nullopt;
    return values;
}

bool LoadRecord(const F4SE::SerializationInterface* a_serialization, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length)
{
    switch (a_type) {
    case kTextureSwapRecord: {
        const auto bytes = ReadArray<std::byte>(a_serialization, a_version, a_length, "texture swap");
        std::vector<RE::TESFormID> refs;
        {
            const std::scoped_lock guard(textureSwapLock);
            const auto add = [&](std::uint32_t saved, pure::TextureSwap swap) {
                if (const auto resolved = a_serialization->ResolveFormID(saved)) textureSwaps[*resolved].push_back(std::move(swap));
            };
            if (bytes && !pure::DecodeTextureSwaps(*bytes, add)) spdlog::error("Fusion:Geck: texture swap record truncated");
            for (const auto& [id, swaps] : textureSwaps) refs.push_back(id);
            anyTextureSwap = !textureSwaps.empty();
        }
        // In case a reference's 3D was set before the record was read.
        for (const auto id : refs) {
            auto* form = RE::TESForm::GetFormByID(id);
            if (auto* ref = form ? form->As<RE::TESObjectREFR>() : nullptr) QueueReapply(*ref);
        }
        return true;
    }
    case kNavMeshRecord: {
        const auto formIds = ReadArray<RE::TESFormID>(a_serialization, a_version, a_length, "navmesh");
        {
            const std::scoped_lock guard(navMeshLock);
            for (const auto saved : formIds.value_or(std::vector<RE::TESFormID>{})) {
                if (const auto resolved = a_serialization->ResolveFormID(saved)) disabledNavMeshes.insert(*resolved);
            }
        }
        CutDisabledNavMeshes();
        return true;
    }
    default:
        return false;
    }
}

CellAttachSink cellAttachSink;

}

void OnGameDataReady()
{
    if (!fusionframework::hooks::Install({ ids::TESObjectREFRSet3D, reinterpret_cast<void*>(&Set3D), reinterpret_cast<void**>(&originalSet3D) },
            "Fusion:Geck SwapTextureOnRef")) {
        spdlog::error("Fusion:Geck Set3D hook unavailable; swapped textures revert when a reference's 3D reloads");
    }
    RE::CellAttachDetachEventSource::CellAttachDetachEventSourceSingleton::GetSingleton().source.RegisterSink(&cellAttachSink);
}

void Load()
{
    const auto* papyrus = F4SE::GetPapyrusInterface();
    if (!papyrus || !papyrus->Register(Register)) spdlog::error("Papyrus registration failed; Fusion:Geck world natives unavailable");
    fusionframework::cosave::Add({ Save, LoadRecord, Revert });
}
}
