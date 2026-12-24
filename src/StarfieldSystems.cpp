#include "pch.h"

#include "StarfieldSystems.h"

#include "GameIDs.h"
#include "Starfield.h"
#include "StarfieldPure.h"
#include "fusionpapyrus/ToTheStars.h"

#include <mutex>

namespace fusionpapyrus::starfield::systems {
namespace {
using Global = std::monostate;
using RE::BSScript::Variable;
constexpr std::uint32_t kRecordVersion = 1;

const B21TTS_Interface* tts = nullptr;  // set once at kPostLoad, before any script runs

std::mutex lock;
pure::PausedTimers paused;

// The B21_ToTheStars callback, or null (then the native returns its neutral value; logged once per native).
template <auto Field>
auto Delegate(const char* a_name)
{
    const auto fn = tts ? tts->*Field : nullptr;
    if (!fn) {
        static std::once_flag once;
        std::call_once(once, [a_name] { spdlog::warn("Fusion:Starfield.{}: no B21_ToTheStars, returns its neutral value", a_name); });
    }
    return fn;
}

// Seconds left on a_script's running real-time timer a_id, read from GameScript::TimerEventHandler (GameIDs.h).
std::optional<float> RunningTimerSeconds(const RE::BSScript::Object* a_script, std::uint32_t a_id)
{
    struct ScriptTimer
    {
        std::uint32_t refCount;
        std::uint32_t fireTime;
        std::uint32_t id;
        std::uint32_t pad;
        const RE::BSScript::Object* script;
    };
    static_assert(offsetof(ScriptTimer, script) == 0x10);
    static REL::Relocation<std::byte**> handlerSlot{ ids::TimerEventHandler };
    static REL::Relocation<std::uint32_t (*)(void*)> currentVMTime{ ids::GetCurrentVMTime };
    auto* handler = *handlerSlot;
    if (!handler) return std::nullopt;
    const auto now = currentVMTime(*reinterpret_cast<void**>(handler + 0x10));
    auto& timerLock = *reinterpret_cast<RE::BSSpinLock*>(handler + 0x70);
    const std::scoped_lock guard(timerLock);
    const auto* const* timers = *reinterpret_cast<ScriptTimer* const**>(handler + 0x78);
    const auto size = *reinterpret_cast<const std::uint32_t*>(handler + 0x88);
    for (std::uint32_t i = 0; timers && i < size; ++i) {
        const auto* timer = timers[i];
        if (timer && timer->script == a_script && timer->id == a_id) return pure::TimerSecondsLeft(timer->fireTime, now);
    }
    return std::nullopt;
}
}

void Connect()
{
    auto* module = ::GetModuleHandleW(tothestars::kModule);
    const auto get = module ? reinterpret_cast<tothestars::GetInterfaceFn>(::GetProcAddress(module, tothestars::kExport)) : nullptr;
    tts = get ? get(B21TTS_INTERFACE_VERSION) : nullptr;
    if (tts) spdlog::info("B21_ToTheStars interface v{} connected", B21TTS_INTERFACE_VERSION);
    else spdlog::info("B21_ToTheStars interface v{} not available: affinity, condition form, crew, ship and planet natives are neutral", B21TTS_INTERFACE_VERSION);
}

void Save(const F4SE::SerializationInterface* a_intfc)
{
    const std::scoped_lock guard(lock);
    const auto bytes = pure::SavePaused(paused);
    if (!bytes.empty() && !a_intfc->WriteRecord(kPausedTimerRecord, kRecordVersion, bytes.data(), static_cast<std::uint32_t>(bytes.size())))
        spdlog::error("Fusion:Starfield: paused timer co-save write failed");
}

bool LoadRecord(const F4SE::SerializationInterface* a_intfc, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length)
{
    if (a_type != kPausedTimerRecord) return false;
    std::string bytes(a_length, '\0');
    if (a_version != kRecordVersion || a_intfc->ReadRecordData(bytes.data(), a_length) != a_length) {
        spdlog::error("Fusion:Starfield: paused timer record v{} ({} bytes) unreadable", a_version, a_length);
        return true;
    }
    const auto handle = [&](std::uint64_t a_saved) { return a_intfc->ResolveHandle(a_saved).value_or(0); };
    const std::scoped_lock guard(lock);
    if (!pure::LoadPaused(bytes, handle, paused)) spdlog::error("Fusion:Starfield: paused timer record truncated");
    return true;
}

void Revert()
{
    const std::scoped_lock guard(lock);
    paused = {};
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;

    // Fallout 4 alone
    vm.BindNativeMethod(kScript, "GetPronoun", +[](Global, RE::TESNPC* a_npc) -> std::int32_t {
        // The ACBS female flag rather than TESNPC::GetSex, which needs an Address Library ID.
        return a_npc ? pure::PronounFromSex(a_npc->IsFemale() ? 1 : 0) : 0;
    });
    vm.BindNativeMethod(kScript, "GetGravityScale", +[](Global, RE::TESObjectREFR* a_ref) {
        const auto get = Delegate<&B21TTS_Interface::getGravityScale>("GetGravityScale");
        return get && a_ref ? get(a_ref) : 1.0f;
    });
    // PauseTimer's native half (the script is a Var: CommonLibF4 cannot bind a ScriptObject parameter). Pause: the
    // running timer's seconds left, kept until resumed (the Papyrus half cancels it); resume: the kept seconds,
    // dropped (the Papyrus half restarts the timer). -1 when there is nothing to pause or resume.
    vm.BindNativeMethod(kScript, "InternalPauseTimer", +[](Global, const Variable* a_script, std::int32_t a_id, bool a_pause) -> float {
        if (!a_script || !a_script->is<RE::BSScript::Object>()) return -1.0f;
        const auto script = RE::BSScript::get<RE::BSScript::Object>(*a_script);
        const auto* type = script ? script->GetTypeInfo() : nullptr;
        if (!type) return -1.0f;
        const auto id = static_cast<std::uint32_t>(a_id);
        pure::PausedTimers::Key key{ script->GetHandle(), type->GetName(), id };
        const std::scoped_lock guard(lock);
        if (!a_pause) return paused.Resume(key);
        if (paused.Has(key)) return -1.0f;
        const auto left = RunningTimerSeconds(script.get(), id);
        if (!left) return -1.0f;
        paused.Pause(std::move(key), *left);
        return *left;
    });

    // B21_ToTheStars
    vm.BindNativeMethod(kScript, "AddPassiveAffinity", +[](Global, RE::Actor* a_actor, float a_amount) {
        if (const auto add = Delegate<&B21TTS_Interface::addPassiveAffinity>("AddPassiveAffinity"); add && a_actor) add(a_actor, a_amount);
    });
    vm.BindNativeMethod(kScript, "Send", +[](Global, RE::TESForm* a_event, RE::TESObjectREFR* a_target) {
        if (const auto send = Delegate<&B21TTS_Interface::affinityEventSend>("Send"); send && a_event) send(a_event, a_target);
    });
    vm.BindNativeMethod(kScript, "IsTrue", +[](Global, RE::TESForm* a_form, RE::TESObjectREFR* a_ref, RE::TESObjectREFR* a_target) {
        const auto isTrue = Delegate<&B21TTS_Interface::conditionFormIsTrue>("IsTrue");
        return isTrue && a_form && isTrue(a_form, a_ref, a_target);
    });
    vm.BindNativeMethod(kScript, "AssignCrew", +[](Global, RE::TESObjectREFR* a_ref, RE::Actor* a_crew) {
        if (const auto assign = Delegate<&B21TTS_Interface::assignCrew>("AssignCrew"); assign && a_ref && a_crew) assign(a_ref, a_crew);
    });
    vm.BindNativeMethod(kScript, "UnassignCrew", +[](Global, RE::TESObjectREFR* a_ref, RE::Actor* a_crew) {
        if (const auto unassign = Delegate<&B21TTS_Interface::unassignCrew>("UnassignCrew"); unassign && a_ref && a_crew) unassign(a_ref, a_crew);
    });
    vm.BindNativeMethod(kScript, "AddToAvailableCrew", +[](Global, RE::Actor* a_actor) {
        const auto add = Delegate<&B21TTS_Interface::addToAvailableCrew>("AddToAvailableCrew");
        return add && a_actor && add(a_actor);
    });
    vm.BindNativeMethod(kScript, "RemoveFromAvailableCrew", +[](Global, RE::Actor* a_actor) {
        if (const auto remove = Delegate<&B21TTS_Interface::removeFromAvailableCrew>("RemoveFromAvailableCrew"); remove && a_actor) remove(a_actor);
    });
    vm.BindNativeMethod(kScript, "GetCrewAssignment", +[](Global, RE::Actor* a_actor) -> RE::TESObjectREFR* {
        const auto get = Delegate<&B21TTS_Interface::getCrewAssignment>("GetCrewAssignment");
        return get && a_actor ? get(a_actor) : nullptr;
    });
    vm.BindNativeMethod(kScript, "GetCurrentShipRef", +[](Global, RE::TESObjectREFR* a_ref) -> RE::Actor* {
        const auto get = Delegate<&B21TTS_Interface::getCurrentShipRef>("GetCurrentShipRef");
        return get && a_ref ? get(a_ref) : nullptr;
    });
    vm.BindNativeMethod(kScript, "GetCurrentPlanet", +[](Global, RE::TESForm* a_refOrLocation) -> RE::TESForm* {
        const auto get = Delegate<&B21TTS_Interface::getCurrentPlanet>("GetCurrentPlanet");
        return get && a_refOrLocation ? get(a_refOrLocation) : nullptr;
    });
    vm.BindNativeMethod(kScript, "ShowMissionBoardMenu", +[](Global, RE::BGSKeyword* a_filter, std::int32_t a_faction) {
        if (const auto show = Delegate<&B21TTS_Interface::showMissionBoardMenu>("ShowMissionBoardMenu")) show(a_filter, a_faction);
    });

    spdlog::info("Fusion:Starfield companion natives bound");
    return true;
}
}
