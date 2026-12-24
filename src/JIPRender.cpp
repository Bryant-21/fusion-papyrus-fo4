#include "pch.h"

#include "GameIDs.h"
#include "JIP.h"
#include "JIPRender.h"
#include "JIPRenderPure.h"

#include "fusionframework/Hooks.h"

#include <atomic>
#include <functional>

namespace fusionpapyrus::render {
namespace {
using Global = std::monostate;
using S = std::string;
using RE::TESForm;

// ---------------------------------------------------------------------------------------------------------------------
// Sound instances: BSAudioManager::GetSoundHandle + BSSoundHandle::SetObjectToFollow (what Sound.Play calls)
// ---------------------------------------------------------------------------------------------------------------------

pure::SoundInstances sounds;
constexpr std::size_t kPruneAbove = 4096;

RE::BSSoundHandle Handle(std::uint32_t a_id)
{
    RE::BSSoundHandle handle;
    handle.soundID = a_id;
    return handle;
}

void PruneSounds(std::uint32_t a_keep)
{
    std::vector<std::uint32_t> finished;
    for (const auto id : sounds.Ids()) {
        auto handle = Handle(id);
        if (id != a_keep && !handle.IsPlaying() && !handle.IsPaused()) finished.push_back(id);
    }
    sounds.Remove(finished);
}

using GetSoundHandle_t = bool(RE::BSAudioManager*, RE::BSSoundHandle&, const RE::BSISoundDescriptor*, float, std::uint32_t,
    RE::BSISoundDescriptor::ExtraResolutionData*);
GetSoundHandle_t* originalGetSoundHandle{};

bool GetSoundHandle(RE::BSAudioManager* a_manager, RE::BSSoundHandle& a_handle, const RE::BSISoundDescriptor* a_descriptor,
    float a_distance, std::uint32_t a_flags, RE::BSISoundDescriptor::ExtraResolutionData* a_data)
{
    const bool made = originalGetSoundHandle(a_manager, a_handle, a_descriptor, a_distance, a_flags, a_data);
    if (made && a_descriptor && a_handle.soundID != static_cast<std::uint32_t>(-1)) {
        sounds.Add(a_handle.soundID, reinterpret_cast<std::uintptr_t>(a_descriptor));
        if (sounds.Size() > kPruneAbove) PruneSounds(a_handle.soundID);
    }
    return made;
}

using Follow_t = void(RE::BSSoundHandle*, const RE::NiAVObject*);
Follow_t* originalFollow{};

void Follow(RE::BSSoundHandle* a_handle, const RE::NiAVObject* a_object)
{
    originalFollow(a_handle, a_object);
    if (a_handle) sounds.Follow(a_handle->soundID, reinterpret_cast<std::uintptr_t>(a_object));
}

std::atomic<bool> soundTracking{ false };

// ---------------------------------------------------------------------------------------------------------------------
// Muzzle flash lights (JohnnyGuitar DisableMuzzleFlashLights)
// ---------------------------------------------------------------------------------------------------------------------

std::atomic<bool> muzzleLightsDisabled{ false };
void (*originalMuzzleAttachLight)(void*){};

void MuzzleAttachLight(void* a_flash)
{
    if (!muzzleLightsDisabled.load(std::memory_order_relaxed)) originalMuzzleAttachLight(a_flash);
}

// ---------------------------------------------------------------------------------------------------------------------
// Sound descriptors
// ---------------------------------------------------------------------------------------------------------------------

// BGSStandardSoundDef (AE 1.11.240 BGSStandardSoundDef::DoResolve / Load read the same offsets).
struct StandardSoundDef {
    std::byte descriptor[0x18];                 // BGSSoundDescriptor
    RE::BSTArray<RE::BSResource::ID> files;     // 18
    std::byte playbackVtable[0x8];              // 30 SoundPlaybackCharacteristics
    std::int8_t frequencyShift;                 // 38
    std::uint8_t frequencyVariance;             // 39
    std::uint8_t priority;                      // 3A
    std::uint8_t staticAttenuationVariance;     // 3B
    std::uint16_t staticAttenuation;            // 3C mB
    std::byte pad3E[0x48 - 0x3E];               // 3E conditions
    std::byte* outputModel;                     // 48 BGSSoundOutput
    std::uint32_t flags;                        // 50 0x3800 looping type (IsLoop), 0xFF0000 sidechain, 0xFF000000 rumble
    std::uint32_t lastResolvedTo;               // 54
};
static_assert(offsetof(StandardSoundDef, outputModel) == 0x48);
static_assert(offsetof(StandardSoundDef, files) == 0x18);
static_assert(offsetof(StandardSoundDef, frequencyShift) == 0x38);
static_assert(offsetof(StandardSoundDef, staticAttenuation) == 0x3C);
static_assert(offsetof(StandardSoundDef, lastResolvedTo) == 0x54);

StandardSoundDef* Standard(RE::BGSSoundDescriptorForm* a_sound)
{
    if (!a_sound || !a_sound->impl) return nullptr;
    static REL::Relocation<void*> from{ RE::RTTI::BGSSoundDescriptor };
    static REL::Relocation<void*> to{ RE::RTTI::BGSStandardSoundDef };
    return static_cast<StandardSoundDef*>(RE::RTDynamicCast(a_sound->impl, 0, from.get(), to.get(), false));
}

pure::SoundPlayback Playback(const StandardSoundDef& a_def)
{
    return { a_def.frequencyShift, a_def.priority, a_def.staticAttenuation };
}

// The source paths Fusion set, so GetSoundSourceFile returns the script's own string while the file is unchanged.
std::mutex sourceLock;
std::unordered_map<std::uint32_t, std::pair<S, RE::BSResource::ID>> sourcePaths;

pure::ResourceID ToPure(const RE::BSResource::ID& a_id) { return { a_id.file, a_id.ext, a_id.dir }; }

// ---------------------------------------------------------------------------------------------------------------------
// Attached lights (AttachLight / RemoveLight)
// ---------------------------------------------------------------------------------------------------------------------

constexpr auto kLightNode = "FusionJIPLight";

struct AttachedLight {
    RE::NiPointer<RE::NiNode> holder;
    RE::NiPointer<RE::BSLight> light;
    RE::TESObjectLIGH* form;
};
std::mutex lightLock;
std::vector<AttachedLight> attachedLights;

RE::NiPointer<RE::BSLight> GenerateLight(RE::TESObjectLIGH* a_form, RE::NiNode* a_holder)
{
    using GenDynamic_t = void*(RE::TESObjectLIGH*, RE::TESObjectREFR*, RE::NiNode*, bool, bool, bool, RE::NiPointer<RE::BSLight>*, float, bool);
    static REL::Relocation<GenDynamic_t*> genDynamic{ RE::ID::TESObjectLIGH::GenDynamic };
    RE::NiPointer<RE::BSLight> light;
    // No requester: the light's own radius, all of the scene lit, as MuzzleFlash::AttachLight does.
    genDynamic(a_form, nullptr, a_holder, true, true, false, &light, 0.0f, false);
    return light;
}

void DropLight(RE::NiPointer<RE::BSLight>& a_light)
{
    auto* state = RE::BSShaderManager::State::GetSingleton();
    if (auto* scene = state ? state->GetShadowSceneNode(0) : nullptr; scene && a_light) scene->RemoveLight(a_light);
    a_light.reset();
}

RE::NiNode* NodeOf(RE::TESObjectREFR* a_ref, const S& a_name)
{
    auto* root = a_ref ? a_ref->Get3D() : nullptr;
    if (!root) return nullptr;
    auto* object = a_name.empty() ? root : root->GetObjectByName(RE::BSFixedString(a_name));
    return object ? object->IsNode() : nullptr;
}

// ---------------------------------------------------------------------------------------------------------------------
// Image space modifier curves (NiFloatInterpolator / NiFloatData)
// ---------------------------------------------------------------------------------------------------------------------

struct FloatCurve {
    float* value;
    std::byte* keys;
    std::uint32_t count;
    std::uint8_t keySize;

    float& Key(std::uint32_t i) const { return *reinterpret_cast<float*>(keys + std::size_t{ i } * keySize + 4); }
    // NiBezFloatKey (16 bytes) carries in/out tangents after the value.
    bool HasTangents() const { return keySize >= 16; }
    float& Tangent(std::uint32_t i, std::uint32_t t) const { return *reinterpret_cast<float*>(keys + std::size_t{ i } * keySize + 8 + 4 * t); }
};

std::optional<FloatCurve> CurveOf(void* a_interpolator)
{
    if (!a_interpolator) return std::nullopt;
    auto* base = static_cast<std::byte*>(a_interpolator);
    FloatCurve curve{ reinterpret_cast<float*>(base + 0x18), nullptr, 0, 0 };
    if (auto* data = *reinterpret_cast<std::byte**>(base + 0x20)) {
        curve.count = *reinterpret_cast<std::uint32_t*>(data + 0x10);
        curve.keys = *reinterpret_cast<std::byte**>(data + 0x18);
        curve.keySize = *reinterpret_cast<std::uint8_t*>(data + 0x24);
        if (!curve.keys || curve.keySize < 8) curve.count = 0;
    }
    return curve;
}

std::vector<float> KeyValues(const FloatCurve& a_curve)
{
    std::vector<float> values;
    for (std::uint32_t i = 0; i < a_curve.count; ++i) values.push_back(a_curve.Key(i));
    return values;
}

void* InterpolatorOf(RE::TESImageSpaceModifier* a_imod, pure::ImadField a_field)
{
    using F = pure::ImadField;
    switch (a_field) {
    case F::kBlur: return a_imod->blurInterpolator.get();
    case F::kDoubleVision: return a_imod->doubleInterpolator.get();
    case F::kRadialStrength: return a_imod->radialBlurStrengthInterpolator.get();
    case F::kRadialRampUp: return a_imod->radialBlurRampupInterpolator.get();
    case F::kRadialStart: return a_imod->radialBlurStartInterpolator.get();
    case F::kDofStrength: return a_imod->depthOfFieldStrengthInterpolator.get();
    case F::kDofDistance: return a_imod->depthOfFieldDistanceInterpolator.get();
    case F::kDofRange: return a_imod->depthOfFieldRangeInterpolator.get();
    case F::kRadialRampDown: return a_imod->radialBlurRampDownInterpolator.get();
    case F::kRadialDownStart: return a_imod->radialBlurDownStartInterpolator.get();
    case F::kMotionBlur: return a_imod->motionBlurStrengthInterpolator.get();
    default: return nullptr;
    }
}

float GetImadTrait(RE::TESImageSpaceModifier* a_imod, std::int32_t a_trait)
{
    if (!a_imod) return 0.0f;
    using F = pure::ImadField;
    auto& data = a_imod->data;
    switch (const auto field = pure::ImadTrait(a_trait)) {
    case F::kNone: return 0.0f;
    case F::kDuration: return data.duration;
    case F::kCenterX: return data.radialBlurCenter.x;
    case F::kCenterY: return data.radialBlurCenter.y;
    case F::kAnimatable: return data.animatable ? 1.0f : 0.0f;
    case F::kRadialUseTarget: return data.useTargetForRadialBlur ? 1.0f : 0.0f;
    case F::kDofUseTarget: return data.useTargetForDepthOfField ? 1.0f : 0.0f;
    case F::kDofMode: return data.depthOfFieldMode;
    default: {
        const auto curve = CurveOf(InterpolatorOf(a_imod, field));
        if (!curve) return 0.0f;
        return curve->count ? pure::CurvePeak(KeyValues(*curve)) : *curve->value;
    }
    }
}

void SetImadTrait(RE::TESImageSpaceModifier* a_imod, std::int32_t a_trait, float a_value)
{
    if (!a_imod) return;
    using F = pure::ImadField;
    auto& data = a_imod->data;
    const auto flag = static_cast<std::int32_t>(a_value) & 3;
    switch (const auto field = pure::ImadTrait(a_trait)) {
    case F::kNone: return;
    case F::kDuration: data.duration = a_value; return;
    case F::kCenterX: data.radialBlurCenter.x = a_value; return;
    case F::kCenterY: data.radialBlurCenter.y = a_value; return;
    case F::kAnimatable: data.animatable = flag != 0; return;
    case F::kRadialUseTarget: data.useTargetForRadialBlur = flag != 0; return;
    case F::kDofUseTarget: data.useTargetForDepthOfField = flag != 0; return;
    case F::kDofMode: data.depthOfFieldMode = static_cast<std::int8_t>(flag); return;
    default: {
        const auto curve = CurveOf(InterpolatorOf(a_imod, field));
        if (!curve) return;
        const auto scale = pure::CurveScale(KeyValues(*curve), a_value);
        for (std::uint32_t i = 0; i < curve->count; ++i) {
            curve->Key(i) = scale ? curve->Key(i) * *scale : a_value;
            for (std::uint32_t t = 0; curve->HasTangents() && t < 2; ++t) curve->Tangent(i, t) = scale ? curve->Tangent(i, t) * *scale : 0.0f;
        }
        *curve->value = a_value;
        return;
    }
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// Sky (Moon: AE 1.11.240 Moon::Moon / Moon::Update use the same offsets)
// ---------------------------------------------------------------------------------------------------------------------

struct MoonView {
    std::byte skyObject[0x38];
    RE::BSString textures[8];        // 38 full, three_wan, half_wan, one_wan, new, one_wax, half_wax, three_wax
    std::byte pad[0xD0 - 0xB8];
    std::int32_t updateTexture;      // D0 Moon::UpdateStatus
};
static_assert(offsetof(MoonView, textures) == 0x38);
static_assert(offsetof(MoonView, updateTexture) == 0xD0);
constexpr std::int32_t kMoonUpdateInitialize = 2;
constexpr std::uint32_t kSkyClimateChanged = 0x40;  // read and cleared by Sky::HandleClimateChange

// Fallout 4 keeps the moon textures on the Masser object; the overrides are kept so a rebuilt moon gets them again.
std::mutex moonLock;
std::array<S, 8> moonOverrides;

void ApplyMoonOverrides()
{
    auto* sky = RE::Sky::GetSingleton();
    auto* moon = sky ? reinterpret_cast<MoonView*>(sky->masser) : nullptr;
    if (!moon) return;
    const std::scoped_lock guard(moonLock);
    for (std::size_t i = 0; i < moonOverrides.size(); ++i)
        if (!moonOverrides[i].empty()) moon->textures[i].Set(moonOverrides[i].c_str(), 0);
    moon->updateTexture = kMoonUpdateInitialize;
}

// SetWeatherTransitionTimeOverride: the GMSTs Sky::UpdateWeather scales every transition by, with their values before.
std::mutex transitionLock;
std::optional<std::pair<float, float>> transitionDefaults;

RE::Setting* GameSetting(const char* a_name)
{
    auto* settings = RE::GameSettingCollection::GetSingleton();
    return settings ? settings->GetSetting(a_name) : nullptr;
}

// SetGameVolume: each slot's category volume before the first change, for the "restore default" form.
std::mutex volumeLock;
std::array<std::optional<float>, 6> volumeDefaults;

RE::BGSSoundCategory* VolumeCategory(std::int32_t a_index)
{
    if (a_index < 0 || a_index >= static_cast<std::int32_t>(pure::kVolumeCategories.size())) return nullptr;
    auto* handler = RE::TESDataHandler::GetSingleton();
    auto* form = handler ? handler->LookupForm(pure::kVolumeCategories[a_index], "Fallout4.esm") : nullptr;
    return form ? form->As<RE::BGSSoundCategory>() : nullptr;
}

void SetCategoryVolume(RE::BGSSoundCategory* a_category, float a_volume)
{
    struct CategoryHandle {
        RE::BSISoundCategory* category;
    } handle{ a_category };
    static REL::Relocation<void (*)(CategoryHandle*, float)> setVolume{ ids::SoundCategoryHandleSetVolume };
    setVolume(&handle, a_volume);
}

// ---------------------------------------------------------------------------------------------------------------------
// Materials (SetMaterialPropertyValue)
// ---------------------------------------------------------------------------------------------------------------------

void SetShapeMaterial(RE::BSGeometry& a_shape, std::int32_t a_trait, float a_value)
{
    auto* shader = a_shape.properties[1] ? netimmerse_cast<RE::BSShaderProperty*>(a_shape.properties[1].get()) : nullptr;
    if (!shader) return;
    if (a_trait == 7) {
        shader->alpha = a_value;
        return;
    }
    auto* lighting = netimmerse_cast<RE::BSLightingShaderProperty*>(shader);
    if (!lighting) return;
    if (a_trait >= 3 && a_trait <= 5) {
        if (auto* emit = lighting->emitColor) (a_trait == 3 ? emit->r : a_trait == 4 ? emit->g : emit->b) = a_value;
        return;
    }
    if (a_trait == 8) {
        lighting->emitColorScale = a_value;
        return;
    }
    if (!lighting->material) return;
    // A unique copy: the material is shared by every reference of the mesh.
    lighting->SetMaterial(lighting->material, true);
    auto* material = static_cast<RE::BSLightingShaderMaterialBase*>(lighting->material);
    if (a_trait == 6) material->smoothness = pure::GlossToSmoothness(a_value);
    else (a_trait == 0 ? material->specularColor.r : a_trait == 1 ? material->specularColor.g : material->specularColor.b) = a_value;
}

void VisitShapes(RE::NiAVObject* a_object, const std::function<void(RE::BSGeometry&)>& a_visit)
{
    if (!a_object) return;
    if (auto* shape = a_object->IsGeometry()) a_visit(*shape);
    else if (auto* node = a_object->IsNode())
        for (auto& child : node->children) VisitShapes(child.get(), a_visit);
}

// ---------------------------------------------------------------------------------------------------------------------
// Natives
// ---------------------------------------------------------------------------------------------------------------------

void SetSoundTraitNumeric(Global, RE::BGSSoundDescriptorForm* a_sound, std::int32_t a_trait, float a_value)
{
    auto* def = Standard(a_sound);
    if (!def) return;
    auto playback = Playback(*def);
    if (!pure::SetSoundTrait(playback, a_trait, a_value)) return;
    def->frequencyShift = playback.frequencyShift;
    def->priority = playback.priority;
    def->staticAttenuation = playback.staticAttenuation;
    if (a_trait != 2 && a_trait != 3) return;
    for (auto& handle : PlayingSounds(a_sound, nullptr)) {
        if (a_trait == 2) handle.SetFrequency(pure::FrequencyMultiplier(playback.frequencyShift));
        else handle.SetStaticAttenuation(playback.staticAttenuation);
    }
}

// ---- sound, material and effect readers ----
// 0/1 min/max attenuation distance: the output model's fade-out start/end (BGSSoundOutput +0x28 pAttenuation,
// DynamicAttenuationCharacteristics::Data at +8: fade in start/end, fade out start/end).
float GetSoundTraitNumeric(Global, RE::BGSSoundDescriptorForm* a_sound, std::int32_t a_trait)
{
    const auto* def = Standard(a_sound);
    if (!def) return 0.0f;
    if (a_trait == 0 || a_trait == 1) {
        const auto* attenuation = def->outputModel ? *reinterpret_cast<std::byte* const*>(def->outputModel + 0x28) : nullptr;
        return attenuation ? *reinterpret_cast<const float*>(attenuation + (a_trait == 0 ? 0x10 : 0x14)) : 0.0f;
    }
    return pure::GetSoundTrait(Playback(*def), a_trait);
}

// FNV SNDD flags with a Fallout 4 field: 4 loop / 9 envelope fast / 10 envelope slow are the looping type
// (0x800 / 0x1000 / 0x2000, one at a time as in the SNDR LNAM); 5 menu sound / 6 2D take SOMUIDefault, as the
// porting tool's output-model rule does, and clearing them restores the sound's own model. Other FNV flags (0 random
// frequency shift, 1-3, 7 360 LFE, 8, 11-13) have no per-sound field: Fallout 4 takes them from the shared output
// model, so they are kept for GetSoundFlag only.
std::mutex soundFlagLock;
std::unordered_map<std::uint32_t, std::uint32_t> fnvSoundFlags;        // sound -> FNV flags set by SetSoundFlag
std::unordered_map<std::uint32_t, std::byte*> originalOutputModels;  // sound -> its own output model
constexpr RE::TESFormID kSomUIDefault = 0x0B75FB;

void SetSoundFlag(Global, RE::BGSSoundDescriptorForm* a_sound, std::int32_t a_flag, std::int32_t a_value)
{
    auto* def = Standard(a_sound);
    if (!def || a_flag < 0 || a_flag > 31) return;
    const std::scoped_lock guard(soundFlagLock);
    auto& flags = fnvSoundFlags[a_sound->GetFormID()];
    flags = a_value ? flags | (1u << a_flag) : flags & ~(1u << a_flag);
    const std::uint32_t loop = a_flag == 4 ? 0x800 : a_flag == 9 ? 0x1000 : a_flag == 10 ? 0x2000 : 0;
    if (loop) def->flags = (def->flags & ~0x3800u) | (a_value ? loop : 0u);
    if (a_flag == 5 || a_flag == 6) {
        originalOutputModels.try_emplace(a_sound->GetFormID(), def->outputModel);
        auto* ui = RE::TESForm::GetFormByID(kSomUIDefault);
        def->outputModel = (flags & 0x60) && ui ? reinterpret_cast<std::byte*>(ui) : originalOutputModels[a_sound->GetFormID()];
    }
    def->lastResolvedTo = 0;
}
// ---- end more ----

bool IsSoundPlaying(Global, RE::BGSSoundDescriptorForm* a_sound, RE::TESObjectREFR* a_ref)
{
    return !PlayingSounds(a_sound, a_ref).empty();
}

S GetSoundSourceFile(Global, RE::BGSSoundDescriptorForm* a_sound)
{
    const auto* def = Standard(a_sound);
    if (!def || def->files.empty()) return {};
    const auto& file = def->files[0];
    {
        const std::scoped_lock guard(sourceLock);
        if (const auto found = sourcePaths.find(a_sound->GetFormID()); found != sourcePaths.end() && found->second.second == file)
            return found->second.first;
    }
    return pure::FormatResourceToken(ToPure(file));
}

void SetSoundSourceFile(Global, RE::BGSSoundDescriptorForm* a_sound, S a_path)
{
    auto* def = Standard(a_sound);
    if (!def || a_path.empty() || a_path.size() > 127) return;
    RE::BSResource::ID id;
    if (const auto token = pure::ParseResourceToken(a_path)) {
        id.file = token->file;
        id.ext = token->ext;
        id.dir = token->dir;
    } else {
        const auto relative = pure::LegacyRelativePath(a_path, "sound");
        if (relative.empty()) return;
        id.GenerateFromPath(("sound\\" + relative).c_str());
    }
    // One file, as JIP's single-file SOUN: a converted folder sound's slots collapse to it.
    if (def->files.empty()) def->files.push_back(id);
    else {
        def->files[0] = id;
        if (def->files.size() > 1) def->files.resize(1);
    }
    def->lastResolvedTo = 0;
    const std::scoped_lock guard(sourceLock);
    sourcePaths[a_sound->GetFormID()] = { a_path, id };
}

std::int32_t GetGameVolume(Global, std::int32_t a_index)
{
    const auto* category = VolumeCategory(a_index);
    return category ? static_cast<std::int32_t>(std::lround(category->volumeMult * 100.0f)) : 0;
}

void SetGameVolume(Global, std::int32_t a_index, std::int32_t a_level)
{
    auto* category = VolumeCategory(a_index);
    if (!category || a_level > 100) return;
    float volume = 0;
    {
        const std::scoped_lock guard(volumeLock);
        auto& original = volumeDefaults[a_index];
        if (a_level < 0) {
            if (!original) return;
            volume = *original;
        } else {
            if (!original) original = category->volumeMult;
            volume = a_level * 0.01f;
        }
    }
    SetCategoryVolume(category, volume);
}

void SetMusicState(Global, std::int32_t a_state)
{
    if (a_state < 0 || a_state > 2) return;
    OnMainThread([a_state] {
        static REL::Relocation<void**> current{ ids::MusicCurrent };
        auto* music = *current;
        if (!music) return;
        // BSIMusicType vfuncs: 1 DoPlay, 2 DoPause, 3 DoFinish(bool immediate).
        auto** vtable = *reinterpret_cast<void***>(music);
        if (a_state == 0) reinterpret_cast<void (*)(void*, bool)>(vtable[3])(music, false);
        else reinterpret_cast<void (*)(void*)>(vtable[a_state == 1 ? 2 : 1])(music);
    });
}

RE::BGSSoundDescriptorForm* GetWeaponSound(Global, RE::TESObjectWEAP* a_weapon, std::int32_t a_slot)
{
    if (!a_weapon) return nullptr;
    const auto& data = a_weapon->weaponData;
    using W = pure::WeaponSound;
    switch (pure::WeaponSoundSlot(a_slot)) {
    case W::kAttack: return data.attackSound;
    case W::kAttack2D: return data.attackSound2D;
    case W::kAttackLoop: return data.attackLoop;
    case W::kAttackFail: return data.attackFailSound;
    case W::kIdle: return data.idleSound;
    case W::kEquip: return data.equipSound;
    case W::kUnequip: return data.unEquipSound;
    case W::kPickup: return a_weapon->pickupSound;
    case W::kPutdown: return a_weapon->putdownSound;
    default: return nullptr;
    }
}

void SetGrassTraitNumeric(Global, TESForm* a_form, std::int32_t a_trait, float a_value)
{
    auto* grass = a_form ? a_form->As<RE::TESGrass>() : nullptr;
    if (!grass) return;
    auto& d = grass->data;
    pure::GrassData g{ d.density, d.minSlopeDegrees, d.maxSlopeDegrees, d.distanceFromWaterLevel,
        static_cast<std::int32_t>(*d.underwater), d.positionRange, d.heightRange, d.colorRange, d.wavePeriod, d.flags };
    if (!pure::SetGrassTrait(g, a_trait, a_value)) return;
    d.density = static_cast<std::int8_t>(g.density);
    d.minSlopeDegrees = static_cast<std::int8_t>(g.minSlope);
    d.maxSlopeDegrees = static_cast<std::int8_t>(g.maxSlope);
    d.distanceFromWaterLevel = static_cast<std::uint16_t>(g.waterDistance);
    d.underwater = static_cast<RE::TESGrass::GRASS_WATER_STATE>(g.waterType);
    d.positionRange = g.positionRange;
    d.heightRange = g.heightRange;
    d.colorRange = g.colorRange;
    d.wavePeriod = g.wavePeriod;
    d.flags = static_cast<std::int8_t>(g.flags);
}

void SetLightTraitNumeric(Global, RE::TESObjectLIGH* a_light, std::int32_t a_trait, float a_value)
{
    if (!a_light) return;
    auto& d = a_light->data;
    pure::LightData l{ d.radius, d.color, d.fallOffExponent, d.fov, a_light->fade };
    if (!pure::SetLightTrait(l, a_trait, a_value)) return;
    d.radius = l.radius;
    d.color = l.color;
    d.fallOffExponent = l.falloff;
    d.fov = l.fov;
    a_light->fade = l.fade;
    // Lights AttachLight made from this form take the change now (GenDynamic reads the form); placed lights on load.
    OnMainThread([a_light] {
        const std::scoped_lock guard(lightLock);
        for (auto& attached : attachedLights) {
            if (attached.form != a_light) continue;
            DropLight(attached.light);
            attached.light = GenerateLight(a_light, attached.holder.get());
        }
    });
}

bool AttachLight(Global, RE::TESObjectREFR* a_ref, S a_node, RE::TESObjectLIGH* a_light, float a_x, float a_y, float a_z)
{
    if (!a_light || !NodeOf(a_ref, a_node)) return false;
    OnMainThread([handle = a_ref->GetHandle(), a_node, a_light, a_x, a_y, a_z] {
        const auto ref = handle.get();
        auto* parent = NodeOf(ref.get(), a_node);
        if (!parent) return;
        RE::NiPointer<RE::NiNode> holder{ new RE::NiNode(0) };
        holder->name = kLightNode;
        holder->local.translate = { a_x, a_y, a_z };
        parent->AttachChild(holder.get(), true);
        auto light = GenerateLight(a_light, holder.get());
        const std::scoped_lock guard(lightLock);
        attachedLights.push_back({ holder, light, a_light });
    });
    return true;
}

void RemoveLight(Global, RE::TESObjectREFR* a_ref, S a_node)
{
    if (!a_ref) return;
    OnMainThread([handle = a_ref->GetHandle(), a_node] {
        const auto ref = handle.get();
        auto* parent = NodeOf(ref.get(), a_node);
        if (!parent) return;
        RE::NiNode* holder = nullptr;
        for (auto& child : parent->children)
            if (child && child->name.c_str() && std::string_view(child->name.c_str()) == kLightNode) {
                holder = child->IsNode();
                break;
            }
        if (!holder) return;
        {
            const std::scoped_lock guard(lightLock);
            const auto found = std::ranges::find_if(attachedLights, [&](const AttachedLight& a) { return a.holder.get() == holder; });
            if (found != attachedLights.end()) {
                DropLight(found->light);
                attachedLights.erase(found);
            }
        }
        parent->DetachChild(holder);
    });
}

void SetMoonTexture(Global, std::int32_t a_index, S a_path)
{
    if (a_index < 0 || a_index > 7) return;
    const auto relative = pure::LegacyRelativePath(a_path, "textures");
    {
        const std::scoped_lock guard(moonLock);
        moonOverrides[a_index] = relative.empty() ? S() : "Data\\Textures\\" + relative;
    }
    OnMainThread(ApplyMoonOverrides);
}

void SetWeatherTransitionTimeOverride(Global, std::int32_t a_seconds)
{
    auto* min = GameSetting("fWeatherTransMin");
    auto* max = GameSetting("fWeatherTransMax");
    if (!min || !max) return;
    const std::scoped_lock guard(transitionLock);
    if (a_seconds <= 0) {
        if (transitionDefaults) {
            min->SetFloat(transitionDefaults->first);
            max->SetFloat(transitionDefaults->second);
            transitionDefaults.reset();
        }
        return;
    }
    if (!transitionDefaults) transitionDefaults = { min->GetFloat(), max->GetFloat() };
    const auto* calendar = RE::Calendar::GetSingleton();
    const float timeScale = calendar && calendar->timeScale ? calendar->timeScale->value : 20.0f;
    const auto hours = pure::TransitionHours(static_cast<float>(a_seconds), timeScale);
    min->SetFloat(hours);
    max->SetFloat(hours);
}

float GetWeatherTraitNumeric(Global, RE::TESWeather* a_weather, std::int32_t a_trait)
{
    if (!a_weather) return 0.0f;
    pure::WeatherView view;
    for (std::size_t i = 0; i < view.cloudSpeedX.size(); ++i) view.cloudSpeedX[i] = a_weather->cloudLayerSpeedX[i];
    for (std::size_t i = 0; i < view.data.size(); ++i) view.data[i] = static_cast<std::uint8_t>(a_weather->weatherData[i]);
    for (std::size_t i = 0; i < view.fog.size(); ++i) view.fog[i] = a_weather->fogData[i];
    return static_cast<float>(pure::WeatherTrait(view, a_trait).value_or(0.0));
}

void SetWindDirection(Global, float a_degrees)
{
    OnMainThread([a_degrees] {
        auto* sky = RE::Sky::GetSingleton();
        if (!sky) return;
        const auto angle = pure::WindAngle(a_degrees);
        static REL::Relocation<float*> shaderWindAngle{ ids::ShaderWindAngle };
        // Sky::UpdateWind writes both only when the weather's direction changes, so the override lasts until then.
        sky->windAngle = angle;
        *shaderWindAngle = angle;
        sky->flags.set(RE::Sky::Flags::kUpdateWind);
    });
}

void TriggerLightningFX(Global)
{
    OnMainThread([] {
        auto* sky = RE::Sky::GetSingleton();
        const auto* weather = sky ? sky->currentWeather : nullptr;
        if (!weather || (static_cast<std::uint8_t>(weather->weatherData[11]) & 0x4) == 0) return;
        // Sky::UpdateSound's thunder: full flash stamped with the app timer's last time (BSTimer +0x18 on OG
        // 1.10.163 and NG 1.10.984, +0x20 on AE 1.11.240, as the two Sky::Update decay loops read it).
        sky->flash = 1.0f;
        sky->flashTime = RE::BSTimer::GetSingleton()->QLastTime();
    });
}

void RefreshCurrentClimate(Global)
{
    OnMainThread([] {
        if (auto* sky = RE::Sky::GetSingleton(); sky && sky->currentClimate) {
            sky->flags.set(static_cast<RE::Sky::Flags>(kSkyClimateChanged));
            ApplyMoonOverrides();
        }
    });
}

float GetImageSpaceModTrait(Global, RE::TESImageSpaceModifier* a_imod, std::int32_t a_trait) { return GetImadTrait(a_imod, a_trait); }

void SetImageSpaceModTrait(Global, RE::TESImageSpaceModifier* a_imod, std::int32_t a_trait, float a_value) { SetImadTrait(a_imod, a_trait, a_value); }

void SetMaterialPropertyValue(Global, RE::TESObjectREFR* a_ref, S a_block, std::int32_t a_trait, float a_value)
{
    if (!a_ref || a_trait < 0 || a_trait > 8 || a_value < 0) return;
    OnMainThread([handle = a_ref->GetHandle(), a_block, a_trait, a_value] {
        const auto ref = handle.get();
        auto* root = ref ? ref->Get3D() : nullptr;
        if (!root) return;
        const auto set = [&](RE::BSGeometry& a_shape) { SetShapeMaterial(a_shape, a_trait, a_value); };
        if (a_block == "*") VisitShapes(root, set);
        else if (auto* object = root->GetObjectByName(RE::BSFixedString(a_block)); object && object->IsGeometry())
            set(*object->IsGeometry());
    });
}

// The value SetMaterialPropertyValue sets, read from the named shape (the first one for "*"). Game thread
// only reads a loaded shader; a missing ref, 3D or shape reads 0.
float GetShapeMaterial(RE::BSGeometry& a_shape, std::int32_t a_trait)
{
    auto* shader = a_shape.properties[1] ? netimmerse_cast<RE::BSShaderProperty*>(a_shape.properties[1].get()) : nullptr;
    if (!shader) return 0.0f;
    if (a_trait == 7) return shader->alpha;
    auto* lighting = netimmerse_cast<RE::BSLightingShaderProperty*>(shader);
    if (!lighting) return 0.0f;
    if (a_trait >= 3 && a_trait <= 5) {
        const auto* emit = lighting->emitColor;
        return emit ? (a_trait == 3 ? emit->r : a_trait == 4 ? emit->g : emit->b) : 0.0f;
    }
    if (a_trait == 8) return lighting->emitColorScale;
    const auto* material = static_cast<RE::BSLightingShaderMaterialBase*>(lighting->material);
    if (!material) return 0.0f;
    if (a_trait == 6) return material->smoothness * 100.0f;
    return a_trait == 0 ? material->specularColor.r : a_trait == 1 ? material->specularColor.g : material->specularColor.b;
}

float GetMaterialPropertyValue(Global, RE::TESObjectREFR* a_ref, S a_block, std::int32_t a_trait)
{
    auto* root = a_ref && a_trait >= 0 && a_trait <= 8 ? a_ref->Get3D() : nullptr;
    if (!root) return 0.0f;
    RE::BSGeometry* shape = nullptr;
    if (a_block == "*") VisitShapes(root, [&](RE::BSGeometry& a_shape) { shape = shape ? shape : &a_shape; });
    else if (auto* object = root->GetObjectByName(RE::BSFixedString(a_block))) shape = object->IsGeometry();
    return shape ? GetShapeMaterial(*shape, a_trait) : 0.0f;
}

bool ToggleHitEffects(Global, std::int32_t a_enable)
{
    static REL::Relocation<bool*> allowGetHit{ ids::AllowGetHitImod };
    if (a_enable >= 0) *allowGetHit = a_enable != 0;
    return *allowGetHit;
}

void UpdatePlayer3D(Global)
{
    OnMainThread([] {
        if (auto* player = RE::PlayerCharacter::GetSingleton()) player->Reset3D(false, 0, true, 0);
    });
}

void SetNthEffectTraitNumeric(Global, TESForm* a_form, std::int32_t a_index, std::int32_t a_trait, float a_value)
{
    auto* item = a_form ? RE::fallout_cast<RE::MagicItem*>(a_form) : nullptr;
    if (!item || a_index < 0 || static_cast<std::uint32_t>(a_index) >= item->listOfEffects.size()) return;
    auto* effect = item->listOfEffects[a_index];
    if (!effect) return;
    pure::EffectData e{ effect->data.magnitude, effect->data.area, effect->data.duration };
    if (!pure::SetEffectTrait(e, a_trait, a_value)) return;
    effect->data.magnitude = e.magnitude;
    effect->data.area = e.area;
    effect->data.duration = e.duration;
}

// 0 magnitude, 1 area, 2 duration, 3 range (FNV 0 self / 1 touch / 2 target from the item's delivery).
float GetNthEffectTraitNumeric(Global, TESForm* a_form, std::int32_t a_index, std::int32_t a_trait)
{
    auto* item = a_form ? RE::fallout_cast<RE::MagicItem*>(a_form) : nullptr;
    if (!item || a_index < 0 || static_cast<std::uint32_t>(a_index) >= item->listOfEffects.size()) return 0.0f;
    const auto* effect = item->listOfEffects[a_index];
    if (!effect) return 0.0f;
    switch (a_trait) {
    case 0: return effect->data.magnitude;
    case 1: return static_cast<float>(effect->data.area);
    case 2: return static_cast<float>(effect->data.duration);
    case 3: {
        // Fallout 4 delivery: 0 self, 1 touch, 2 aimed, 3 target actor, 4 target location.
        const auto delivery = static_cast<std::int32_t>(item->GetDelivery());
        return static_cast<float>(delivery <= 1 ? delivery : 2);
    }
    default: return 0.0f;
    }
}
}

void OnMainThread(std::function<void()> a_task)
{
    if (const auto* tasks = F4SE::GetTaskInterface()) tasks->AddTask(std::move(a_task));
}

std::vector<RE::BSSoundHandle> PlayingSounds(RE::BGSSoundDescriptorForm* a_sound, RE::TESObjectREFR* a_ref)
{
    std::vector<RE::BSSoundHandle> playing;
    if (!a_sound || !soundTracking) return playing;
    std::vector<std::uintptr_t> objects;
    if (a_ref) {
        for (const bool firstPerson : { false, true })
            if (const auto* object = a_ref->Get3D(firstPerson)) objects.push_back(reinterpret_cast<std::uintptr_t>(object));
        if (objects.empty()) return playing;
    }
    const auto* descriptor = static_cast<const RE::BSISoundDescriptor*>(a_sound);
    for (const auto id : sounds.Find(reinterpret_cast<std::uintptr_t>(descriptor), objects)) {
        auto handle = Handle(id);
        if (handle.IsPlaying()) playing.push_back(handle);
    }
    return playing;
}

void SetMuzzleFlashLightsDisabled(bool a_disabled) { muzzleLightsDisabled = a_disabled; }

void Install()
{
    const fusionframework::hooks::Hook soundHooks[]{
        { RE::ID::BSAudioManager::GetSoundHandle, reinterpret_cast<void*>(&GetSoundHandle), reinterpret_cast<void**>(&originalGetSoundHandle) },
        { RE::ID::BSSoundHandle::SetObjectToFollow, reinterpret_cast<void*>(&Follow), reinterpret_cast<void**>(&originalFollow) },
    };
    soundTracking = fusionframework::hooks::Install(soundHooks, "Fusion:JIP sound instances");
    if (!soundTracking) spdlog::error("Fusion:JIP sound hooks unavailable; IsSoundPlaying / StopSoundAlt see no sounds");
    const fusionframework::hooks::Hook muzzle{ ids::MuzzleFlashAttachLight, reinterpret_cast<void*>(&MuzzleAttachLight),
        reinterpret_cast<void**>(&originalMuzzleAttachLight) };
    if (!fusionframework::hooks::Install(muzzle, "Fusion:JohnnyGuitar muzzle flash lights"))
        spdlog::error("Fusion:JohnnyGuitar DisableMuzzleFlashLights unavailable");
}

bool RegisterJIP(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    using jip::kScript;
    vm.BindNativeMethod(kScript, "SetSoundTraitNumeric", SetSoundTraitNumeric);
    vm.BindNativeMethod(kScript, "IsSoundPlaying", IsSoundPlaying);
    vm.BindNativeMethod(kScript, "GetSoundSourceFile", GetSoundSourceFile);
    vm.BindNativeMethod(kScript, "SetSoundSourceFile", SetSoundSourceFile);
    vm.BindNativeMethod(kScript, "GetGameVolume", GetGameVolume);
    vm.BindNativeMethod(kScript, "SetGameVolume", SetGameVolume);
    vm.BindNativeMethod(kScript, "SetMusicState", SetMusicState);
    vm.BindNativeMethod(kScript, "GetWeaponSound", GetWeaponSound);
    vm.BindNativeMethod(kScript, "SetGrassTraitNumeric", SetGrassTraitNumeric);
    vm.BindNativeMethod(kScript, "SetLightTraitNumeric", SetLightTraitNumeric);
    vm.BindNativeMethod(kScript, "AttachLight", AttachLight);
    vm.BindNativeMethod(kScript, "RemoveLight", RemoveLight);
    vm.BindNativeMethod(kScript, "SetMoonTexture", SetMoonTexture);
    vm.BindNativeMethod(kScript, "SetWeatherTransitionTimeOverride", SetWeatherTransitionTimeOverride);
    vm.BindNativeMethod(kScript, "GetWeatherTraitNumeric", GetWeatherTraitNumeric);
    vm.BindNativeMethod(kScript, "SetWindDirection", SetWindDirection);
    vm.BindNativeMethod(kScript, "TriggerLightningFX", TriggerLightningFX);
    vm.BindNativeMethod(kScript, "RefreshCurrentClimate", RefreshCurrentClimate);
    vm.BindNativeMethod(kScript, "GetImageSpaceModTrait", GetImageSpaceModTrait);
    vm.BindNativeMethod(kScript, "SetImageSpaceModTrait", SetImageSpaceModTrait);
    vm.BindNativeMethod(kScript, "SetMaterialPropertyValue", SetMaterialPropertyValue);
    vm.BindNativeMethod(kScript, "ToggleHitEffects", ToggleHitEffects);
    vm.BindNativeMethod(kScript, "UpdatePlayer3D", UpdatePlayer3D);
    vm.BindNativeMethod(kScript, "SetNthEffectTraitNumeric", SetNthEffectTraitNumeric);

    vm.BindNativeMethod(kScript, "GetSoundTraitNumeric", GetSoundTraitNumeric);
    vm.BindNativeMethod(kScript, "SetSoundFlag", SetSoundFlag);
    vm.BindNativeMethod(kScript, "GetMaterialPropertyValue", GetMaterialPropertyValue);
    vm.BindNativeMethod(kScript, "GetNthEffectTraitNumeric", GetNthEffectTraitNumeric);
    spdlog::info("Fusion:JIP render / sound / weather natives bound");
    return true;
}
}
