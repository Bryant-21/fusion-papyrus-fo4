#include "pch.h"

#include "kNVSE.h"
#include "kNVSEPure.h"
#include "NVSE.h"
#include "NVSEPure.h"

#include "fusionframework/AnimationBridgeAPI.h"
#include "fusionframework/Task.h"

#include <array>
#include <atomic>
#include <chrono>
#include <mutex>

// kNVSE animation commands over FusionFramework's animation bridge: the bridge plays the clips the porting tool wrote
// from the KFs the scripts name.
namespace fusionpapyrus::knvse {
namespace {
using Global = std::monostate;
using S = std::string;
using RE::BSScript::Variable;
using ObjectPtr = RE::BSTSmartPointer<RE::BSScript::Object>;
using nvse::pure::ArrayID;
using nvse::pure::Element;

const FusionAnimationBridgeAPI* Bridge()
{
    static const FusionAnimationBridgeAPI* api = [] {
        auto* module = ::GetModuleHandleW(L"FusionFramework.dll");
        const auto get = module ? reinterpret_cast<FusionAnimationBridgeGetAPI>(::GetProcAddress(module, "FusionFramework_GetAnimationBridgeAPI")) : nullptr;
        const auto* found = get ? get() : nullptr;
        if (!FUSIONAB_HAS(found, SetClipTextKeys)) {
            spdlog::warn("Fusion:kNVSE: FusionFramework.dll has no clip-override bridge; kNVSE animation commands do nothing");
            return static_cast<const FusionAnimationBridgeAPI*>(nullptr);
        }
        return found;
    }();
    return api;
}

// ---- Condition lambdas: the porting tool lowers each to a member function of the calling script ----------------

// The owner is the calling script's object, or for a converted UDF (a Global function) only its class name.
struct Call
{
    pure::Key key;
    ObjectPtr owner;
    S ownerClass;
    S function;
};

std::mutex g_lock;
pure::Conditions g_conditions;
std::vector<Call> g_calls;
std::atomic_bool g_ticking;

void Apply(const pure::Key& a_key, bool a_enable)
{
    if (const auto* bridge = Bridge()) {
        bridge->SetClipOverride(a_key.actor ? RE::TESForm::GetFormByID(a_key.actor) : nullptr,
            a_key.weapon ? RE::TESForm::GetFormByID(a_key.weapon) : nullptr, a_key.firstPerson ? 1 : 0, a_key.path.c_str(), a_enable);
    }
}

std::optional<bool> Truth(const Variable& a_value)
{
    if (a_value.is<bool>()) return RE::BSScript::get<bool>(a_value);
    if (a_value.is<std::int32_t>()) return RE::BSScript::get<std::int32_t>(a_value) != 0;
    if (a_value.is<float>()) return RE::BSScript::get<float>(a_value) != 0.0f;
    return std::nullopt;
}

void Answer(const pure::Key& a_key, std::optional<bool> a_value)
{
    std::optional<bool> change;
    {
        std::scoped_lock lock(g_lock);
        change = g_conditions.Answer(a_key, a_value);
    }
    if (change) Apply(a_key, *change);
}

class ConditionCallback final : public RE::BSScript::IStackCallbackFunctor {
public:
    explicit ConditionCallback(pure::Key a_key) : _key(std::move(a_key)) {}

    void CallQueued() override {}
    void CallCanceled() override { Answer(_key, std::nullopt); }
    void StartMultiDispatch() override {}
    void EndMultiDispatch() override {}
    void operator()(Variable a_result) override { Answer(_key, Truth(a_result)); }

private:
    pure::Key _key;
};

void Poll()
{
    std::vector<Call> calls;
    {
        std::scoped_lock lock(g_lock);
        for (const auto& key : g_conditions.StartPoll()) {
            if (const auto call = std::ranges::find(g_calls, key, &Call::key); call != g_calls.end()) calls.push_back(*call);
        }
    }
    auto* vm = RE::GameVM::GetSingleton() ? RE::GameVM::GetSingleton()->GetVM().get() : nullptr;
    for (const auto& call : calls) {
        // An actor that is not loaded keeps its last answer; releasing the key lets the next tick ask again.
        if (call.key.actor) {
            const auto* subject = RE::TESForm::GetFormByID<RE::TESObjectREFR>(call.key.actor);
            if (!subject || !subject->Get3D()) {
                Answer(call.key, std::nullopt);
                continue;
            }
        }
        const RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> callback{ new ConditionCallback(call.key) };
        const auto noArguments = [](RE::BSScrapArray<Variable>&) { return true; };
        const bool dispatched = vm && (call.owner ? vm->DispatchMethodCall(call.owner, RE::BSFixedString(call.function), noArguments, callback)
                                                  : vm->DispatchStaticCall(RE::BSFixedString(call.ownerClass), RE::BSFixedString(call.function), noArguments, callback));
        if (!dispatched) {
            Answer(call.key, std::nullopt);
        }
    }
}

// A Var argument arrives boxed: its value is the inner variable.
const Variable* Unboxed(const Variable* a_value)
{
    return a_value && a_value->is<Variable>() ? RE::BSScript::get<Variable>(*a_value) : a_value;
}

ObjectPtr AsObject(const Variable* a_value)
{
    a_value = Unboxed(a_value);
    return a_value && a_value->is<RE::BSScript::Object>() ? RE::BSScript::get<RE::BSScript::Object>(*a_value) : nullptr;
}

S AsClassName(const Variable* a_value)
{
    a_value = Unboxed(a_value);
    return a_value && a_value->is<RE::BSFixedString>() ? S(RE::BSScript::get<RE::BSFixedString>(*a_value).c_str()) : S();
}

std::int32_t Registration(pure::Key a_key, bool a_enable, bool a_poll, const Variable* a_owner, const S& a_function)
{
    const auto* bridge = Bridge();
    if (!bridge) return 0;
    auto* actor = a_key.actor ? RE::TESForm::GetFormByID(a_key.actor) : nullptr;
    auto* weapon = a_key.weapon ? RE::TESForm::GetFormByID(a_key.weapon) : nullptr;
    const auto owner = AsObject(a_owner);
    const S ownerClass = owner ? S() : AsClassName(a_owner);
    const bool conditional = a_enable && (owner || !ownerClass.empty()) && !a_function.empty();
    bool wasOn;
    {
        std::scoped_lock lock(g_lock);
        std::erase_if(g_calls, [&](const Call& call) { return call.key == a_key; });
        wasOn = conditional ? g_conditions.Add(a_key, a_poll) : g_conditions.Remove(a_key);
        if (conditional) g_calls.push_back({ a_key, owner, ownerClass, a_function });
    }
    // A conditional registration starts off; the first condition answer turns it on. Disabling resolves the path too.
    const bool resolved = bridge->SetClipOverride(actor, weapon, a_key.firstPerson ? 1 : 0, a_key.path.c_str(), a_enable && !conditional);
    if (wasOn && conditional) Apply(a_key, false);
    if (conditional && !g_ticking.exchange(true)) {
        fusionframework::task::Every(std::chrono::milliseconds(250), [] {
            std::scoped_lock lock(g_lock);
            return !g_conditions.Empty();
        }, Poll);
    }
    return resolved ? 1 : 0;
}

// aiMatchBaseGroupId is accepted and ignored: overrides match FO4 clip names, not FNV group ids.
std::int32_t SetActorAnimationPath(Global, RE::Actor* a_actor, std::int32_t a_firstPerson, std::int32_t a_enable, S a_path, std::int32_t a_poll,
    const Variable* a_owner, S a_condition, std::int32_t a_matchBaseGroupId)
{
    (void)a_matchBaseGroupId;
    // kNVSE: no reference means every actor, except that first person can only be the player.
    RE::Actor* actor = a_actor;
    if (!actor && a_firstPerson) actor = RE::PlayerCharacter::GetSingleton();
    return Registration({ actor ? actor->GetFormID() : 0, 0, a_firstPerson != 0, pure::NormalizePath(a_path) }, a_enable != 0, a_poll != 0, a_owner, a_condition);
}

ArrayID MakeArray(const std::vector<Element>& a_values)
{
    std::scoped_lock lock(nvse::ArrayLock());
    return nvse::Arrays().FromValues(a_values);
}

// The clip's table text keys; nullopt for a path no converted clip answers to.
std::optional<std::vector<std::pair<float, S>>> Keys(const FusionAnimationBridgeAPI& a_bridge, const S& a_path)
{
    const auto count = a_bridge.GetClipTextKeys(a_path.c_str(), nullptr, nullptr, 0);
    if (count < 0) return std::nullopt;
    std::vector<float> times(static_cast<std::size_t>(count));
    std::vector<const char*> values(static_cast<std::size_t>(count));
    a_bridge.GetClipTextKeys(a_path.c_str(), times.data(), values.data(), count);
    std::vector<std::pair<float, S>> keys;
    for (std::int32_t i = 0; i < count; ++i) keys.emplace_back(times[i], values[i] ? values[i] : "");
    return keys;
}

bool StoreKeys(const FusionAnimationBridgeAPI& a_bridge, const S& a_path, const std::vector<std::pair<float, S>>& a_keys)
{
    std::vector<float> times;
    std::vector<const char*> values;
    for (const auto& [time, value] : a_keys) {
        times.push_back(time);
        values.push_back(value.c_str());
    }
    return a_bridge.SetClipTextKeys(a_path.c_str(), times.data(), values.data(), static_cast<int>(a_keys.size()));
}
}

std::vector<std::string> KfFilesInFolder(const std::string& a_folder, const std::string& a_filter)
{
    const auto* bridge = Bridge();
    if (!FUSIONAB_HAS(bridge, GetClipSources)) return {};
    std::vector<const char*> sources(static_cast<std::size_t>(bridge->GetClipSources(nullptr, 0)));
    sources.resize(std::min(sources.size(), static_cast<std::size_t>(bridge->GetClipSources(sources.data(), static_cast<int>(sources.size())))));
    return pure::KfNamesInFolder({ sources.begin(), sources.end() }, a_folder, a_filter);
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;

    vm.BindNativeMethod(kScript, "SetActorAnimationPath", SetActorAnimationPath, false, false);

    vm.BindNativeMethod(kScript, "SetWeaponAnimationPath", +[](Global, RE::TESForm* a_weapon, std::int32_t a_firstPerson, std::int32_t a_enable, S a_path) -> std::int32_t {
        if (!a_weapon || !a_weapon->As<RE::TESObjectWEAP>()) return 0;
        return Registration({ 0, a_weapon->GetFormID(), a_firstPerson != 0, pure::NormalizePath(a_path) }, a_enable != 0, false, nullptr, {});
    }, false, false);

    vm.BindNativeMethod(kScript, "PlayAnimationPath", +[](Global, RE::Actor* a_actor, S a_path, std::int32_t a_firstPerson) -> std::int32_t {
        const auto* bridge = Bridge();
        return bridge && a_actor && bridge->PlayClip(a_actor, a_path.c_str(), a_firstPerson) ? 1 : 0;
    }, false, false);

    vm.BindNativeMethod(kScript, "GetAnimationAttributes", +[](Global, S a_path) -> std::int32_t {
        const auto* bridge = Bridge();
        if (!bridge) return 0;
        const auto count = bridge->GetClipTextKeys(a_path.c_str(), nullptr, nullptr, 0);
        if (count < 0) return 0;
        std::vector<float> times(static_cast<std::size_t>(count));
        std::vector<const char*> values(static_cast<std::size_t>(count));
        bridge->GetClipTextKeys(a_path.c_str(), times.data(), values.data(), count);
        std::vector<Element> timeElements;
        std::vector<Element> valueElements;
        for (std::int32_t i = 0; i < count; ++i) {
            timeElements.emplace_back(static_cast<double>(times[i]));
            valueElements.emplace_back(S(values[i]));
        }
        const auto timeArray = MakeArray(timeElements);
        const auto valueArray = MakeArray(valueElements);
        auto stem = pure::NormalizePath(a_path);
        stem = stem.substr(stem.find_last_of('\\') + 1);
        stem = stem.substr(0, stem.rfind('.'));
        // shortcut: only the keys a converted clip knows; kNVSE's live sequence fields (weights, times, state) are not kept.
        std::scoped_lock lock(nvse::ArrayLock());
        auto& arrays = nvse::Arrays();
        const auto map = arrays.Create(nvse::pure::ArrayKind::kStringMap);
        arrays.Set(map, nvse::pure::Key{ S("sequenceName") }, Element{ stem });
        arrays.Set(map, nvse::pure::Key{ S("textKeyTimes") }, Element{ nvse::pure::ArrayRef{ timeArray } });
        arrays.Set(map, nvse::pure::Key{ S("textKeyValues") }, Element{ nvse::pure::ArrayRef{ valueArray } });
        return map;
    }, true, false);

    vm.BindNativeMethod(kScript, "SetAnimTextKeys", +[](Global, S a_path, std::int32_t a_times, std::int32_t a_values, std::int32_t) -> std::int32_t {
        const auto* bridge = Bridge();
        if (!bridge) return 0;
        std::vector<float> times;
        std::vector<S> values;
        {
            std::scoped_lock lock(nvse::ArrayLock());
            auto& arrays = nvse::Arrays();
            const auto* timeArray = arrays.Get(a_times);
            const auto* valueArray = arrays.Get(a_values);
            if (!timeArray || !valueArray) return 0;
            for (const auto& [key, element] : timeArray->items) {
                const auto* number = std::get_if<double>(&element);
                times.push_back(number ? static_cast<float>(*number) : 0.0f);
            }
            for (const auto& [key, element] : valueArray->items) {
                const auto* text = std::get_if<S>(&element);
                values.push_back(text ? *text : S());
            }
        }
        if (times.size() != values.size()) return 0;  // kNVSE: the two arrays must be the same size
        std::vector<const char*> pointers;
        for (const auto& value : values) pointers.push_back(value.c_str());
        return bridge->SetClipTextKeys(a_path.c_str(), times.data(), pointers.data(), static_cast<int>(times.size())) ? 1 : 0;
    }, true, false);

    vm.BindNativeMethod(kScript, "GetAnimTextKeyTime", +[](Global, RE::Actor*, S a_path, S a_key) -> float {
        const auto* bridge = Bridge();
        const auto keys = bridge ? Keys(*bridge, a_path) : std::nullopt;
        if (!keys) return -1.0f;
        const auto found = std::ranges::find(*keys, a_key, &std::pair<float, S>::second);
        return found == keys->end() ? -1.0f : found->first;
    }, true, false);

    vm.BindNativeMethod(kScript, "AddAnimTextKey", +[](Global, S a_path, float a_time, S a_key) -> std::int32_t {
        const auto* bridge = Bridge();
        auto keys = bridge ? Keys(*bridge, a_path) : std::nullopt;
        if (!keys) return 0;
        keys->emplace_back(a_time, a_key);
        return StoreKeys(*bridge, a_path, *keys) ? 1 : 0;
    }, true, false);

    vm.BindNativeMethod(kScript, "RemoveAnimTextKey", +[](Global, S a_path, std::int32_t a_index) -> std::int32_t {
        const auto* bridge = Bridge();
        auto keys = bridge ? Keys(*bridge, a_path) : std::nullopt;
        if (!keys || a_index < 0 || a_index >= static_cast<std::int32_t>(keys->size())) return 0;
        keys->erase(keys->begin() + a_index);
        return StoreKeys(*bridge, a_path, *keys) ? 1 : 0;
    }, true, false);

    vm.BindNativeMethod(kScript, "LoadAnimation", +[](Global, RE::Actor*, S a_path, std::int32_t) -> std::int32_t {
        const auto* bridge = Bridge();
        return bridge && bridge->GetClipTextKeys(a_path.c_str(), nullptr, nullptr, 0) >= 0 ? 1 : 0;
    }, true, false);

    vm.BindNativeMethod(kScript, "CreateIdleAnimForm", +[](Global, S a_path, std::int32_t) -> RE::TESIdleForm* {
        const auto* bridge = Bridge();
        return FUSIONAB_HAS(bridge, CreateClipIdle) ? static_cast<RE::TESIdleForm*>(bridge->CreateClipIdle(a_path.c_str(), 0)) : nullptr;
    }, false, false);

    vm.BindNativeMethod(kScript, "CopyAnimationsToForm", +[](Global, RE::TESForm* a_from, RE::TESForm* a_to) -> std::int32_t {
        const auto* bridge = Bridge();
        return FUSIONAB_HAS(bridge, CopyClipOverrides) ? bridge->CopyClipOverrides(a_from, a_to) : 0;
    }, false, false);

    spdlog::info("Fusion:kNVSE natives bound");
    return true;
}
}
