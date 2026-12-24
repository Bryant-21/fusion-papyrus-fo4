#include "pch.h"

#include "NVSEEvents.h"

#include "GameIDs.h"
#include "NVSE.h"
#include "NVSEEventsPure.h"
#include "Settings.h"

#include "fusionframework/Hooks.h"
#include "fusionframework/InputHandlers.h"
#include "fusionframework/PlayerUpdate.h"
#include "fusionui/fo4/MenuRefs.h"

#include <atomic>
#include <memory>
#include <mutex>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>

namespace fusionpapyrus::nvse::events {
namespace {
using Global = std::monostate;
using RE::BSScript::Variable;
using Value = std::variant<std::monostate, const RE::TESForm*, std::int32_t, std::string>;

std::mutex g_lock;
std::vector<pure::Handler> g_handlers;
std::vector<pure::Handler> g_mainLoop;
std::atomic<bool> g_anyHandlers{ false };
std::set<std::string> g_loadedAsked;     // cleared on every load and new game
std::set<std::string> g_restartedAsked;  // never cleared: once per session
std::string g_loadingSave;

struct LastHit
{
    std::uint32_t attacker = 0;
    std::uint32_t weapon = 0;
};
std::unordered_map<std::uint32_t, LastHit> g_lastHits;

// The latest explosion hit (ShowOff:OnExplosionHit): GetExplosionHitDamage / SetExplosionHitDamage read and change it.
struct ExplosionHit
{
    std::uint32_t target = 0;
    float damage = 0.0F;
};
ExplosionHit g_explosionHit;  // under g_lock
constexpr std::uint32_t kHealthAV = 0x2D4;  // Fallout4.esm Health

auto VM()
{
    auto* game = RE::GameVM::GetSingleton();
    return game ? game->GetVM() : nullptr;
}

std::atomic<std::shared_ptr<const pure::Subscriptions>> g_subscriptions;

// Under g_lock, after every registry change.
void Refresh()
{
    g_anyHandlers = !g_handlers.empty() || !g_mainLoop.empty();
    g_subscriptions = std::make_shared<const pure::Subscriptions>(pure::Subscribe(g_handlers, !g_mainLoop.empty(), kPlayGroupPrefix, kAnimActionPrefix));
}

// False when nothing is registered for a_event: callers skip the lock and the copies.
bool Subscribed(std::string_view a_event)
{
    const auto subs = g_subscriptions.load();
    return subs && pure::ContainsLower(subs->events, a_event);
}

std::vector<std::string> Targets(std::string_view a_event, const std::array<std::uint32_t, 3>& a_args = {})
{
    if (!g_anyHandlers || !Subscribed(a_event)) return {};
    const std::scoped_lock guard(g_lock);
    return pure::Targets(g_handlers, a_event, a_args);
}

std::uint32_t IDOf(const RE::TESForm* a_form) { return a_form ? a_form->GetFormID() : 0; }

std::vector<pure::Handler> HandlersOf(std::string_view a_event)
{
    if (!g_anyHandlers || !Subscribed(a_event)) return {};
    const auto event = pure::Lower(a_event);
    const std::scoped_lock guard(g_lock);
    std::vector<pure::Handler> found;
    for (const auto& handler : g_handlers)
        if (handler.event == event) found.push_back(handler);
    return found;
}

// A filter naming an actor or a FormList of actors (0: any).
bool AcceptsActor(std::uint32_t a_filter, const RE::TESForm* a_actor)
{
    std::vector<std::uint32_t> listed;
    if (const auto* list = a_filter ? RE::TESForm::GetFormByID<RE::BGSListForm>(a_filter) : nullptr)
        for (const auto* form : list->arrayOfForms) listed.push_back(IDOf(form));
    return pure::FilterAccepts(a_filter, IDOf(a_actor), listed);
}

bool IsA(RE::BSScript::IVirtualMachine& a_vm, const RE::TESForm& a_form, std::string_view a_class)
{
    RE::BSTSmartPointer<RE::BSScript::ObjectTypeInfo> type;
    if (!a_vm.GetScriptObjectType(static_cast<std::uint32_t>(a_form.GetFormType()), type)) return false;
    for (const auto* info = type.get(); info; info = info->parentTypeInfo.get())
        if (pure::Lower(info->name.c_str()) == pure::Lower(a_class)) return true;
    return false;
}

struct Slot
{
    Value value;
    RE::BSScript::TypeInfo::RawType type = RE::BSScript::TypeInfo::RawType::kNone;
    std::string objectClass;
    bool self = false;  // the parameter named B21This
};

// A handler's resolved Global function: the script lookup, function scan and parameter layout, kept per UDF string.
struct Resolved
{
    std::string script;
    std::string function;
    RE::BSTSmartPointer<RE::BSScript::ObjectTypeInfo> type;  // keeps the function alive
    std::vector<Slot> params;
};

struct TransparentHash
{
    using is_transparent = void;
    std::size_t operator()(std::string_view a_text) const { return std::hash<std::string_view>{}(a_text); }
};
std::mutex g_resolvedLock;
std::unordered_map<std::string, std::shared_ptr<const Resolved>, TransparentHash, std::equal_to<>> g_resolved;

// Script reloads and game loads can replace the script types the cache holds.
void ClearResolved()
{
    const std::scoped_lock guard(g_resolvedLock);
    g_resolved.clear();
}

std::shared_ptr<const Resolved> Resolve(RE::BSScript::IVirtualMachine& a_vm, const std::string& a_udf)
{
    {
        const std::scoped_lock guard(g_resolvedLock);
        if (const auto found = g_resolved.find(std::string_view(a_udf)); found != g_resolved.end()) return found->second;
    }
    auto resolved = std::make_shared<Resolved>();
    const auto [script, function] = pure::SplitHandler(a_udf);
    resolved->script = script;
    resolved->function = function;
    if (!a_vm.GetScriptObjectType(RE::BSFixedString(script), resolved->type) || !resolved->type) {
        spdlog::warn("Fusion:NVSE event handler: no script {}", script);
        return nullptr;
    }
    const RE::BSScript::IFunction* call = nullptr;
    const auto* functions = resolved->type->GetGlobalFuncIter();
    for (std::uint32_t i = 0; functions && i < resolved->type->GetNumGlobalFuncs(); ++i)
        if (functions[i].func && pure::Lower(functions[i].func->GetName().c_str()) == pure::Lower(function)) call = functions[i].func.get();
    if (!call) {
        spdlog::warn("Fusion:NVSE event handler: {} has no Global {}()", script, function);
        return nullptr;
    }
    for (std::uint32_t i = 0; i < call->GetParamCount(); ++i) {
        RE::BSFixedString name;
        RE::BSScript::TypeInfo param;
        call->GetParam(i, name, param);
        Slot slot;
        slot.type = param.GetRawType();
        if (param.IsObject())
            if (const auto* object = static_cast<RE::BSScript::ObjectTypeInfo*>(param.GetComplexType())) slot.objectClass = object->name.c_str();
        slot.self = pure::Lower(name.c_str()) == "b21this";
        resolved->params.push_back(std::move(slot));
    }
    const std::scoped_lock guard(g_resolvedLock);
    return g_resolved.try_emplace(a_udf, std::move(resolved)).first->second;
}

// Runs a_udf's Global Call(): its parameters take a_args in order, except one named B21This (the porting tool's calling
// reference), which takes a_self. A value the parameter cannot hold (a note into an ObjectReference) passes None.
void Dispatch(const std::string& a_udf, const RE::TESForm* a_self, const std::vector<Value>& a_args)
{
    const auto vm = VM();
    if (!vm) return;
    const auto resolved = Resolve(*vm, a_udf);
    if (!resolved) return;
    std::vector<Slot> slots = resolved->params;
    std::size_t next = 0;
    for (auto& slot : slots) {
        if (slot.self) slot.value = a_self;
        else if (next < a_args.size()) slot.value = a_args[next++];
    }
    using RawType = RE::BSScript::TypeInfo::RawType;
    const RE::BSTThreadScrapFunction<bool(RE::BSScrapArray<Variable>&)> arguments{ [vm, slots](RE::BSScrapArray<Variable>& out) {
        RE::BSScrapArray<Variable> values{ static_cast<std::uint32_t>(slots.size()) };
        for (std::size_t i = 0; i < slots.size(); ++i) {
            const auto& slot = slots[i];
            auto& value = values[static_cast<std::uint32_t>(i)];
            if (const auto* form = std::get_if<const RE::TESForm*>(&slot.value)) {
                if (*form && slot.type == RawType::kObject && IsA(*vm, **form, slot.objectClass))
                    fusionframework::papyrus::PackForm(*vm, static_cast<std::uint32_t>((*form)->GetFormType()), *form, value);
            } else if (const auto* number = std::get_if<std::int32_t>(&slot.value)) {
                if (slot.type == RawType::kInt) value = *number;
                else if (slot.type == RawType::kFloat) value = static_cast<float>(*number);
                else if (slot.type == RawType::kBool) value = *number != 0;
            } else if (const auto* text = std::get_if<std::string>(&slot.value)) {
                if (slot.type == RawType::kString) value = RE::BSFixedString(*text);
            }
            // Unset slots keep the parameter type's default: Papyrus resets them to None / 0 / "".
            if (value.is<std::nullptr_t>()) {
                if (slot.type == RawType::kInt) value = std::int32_t{ 0 };
                else if (slot.type == RawType::kFloat) value = 0.0F;
                else if (slot.type == RawType::kBool) value = false;
                else if (slot.type == RawType::kString) value = RE::BSFixedString("");
            }
        }
        out = std::move(values);
        return true;
    } };
    vm->DispatchStaticCall(RE::BSFixedString(resolved->script), RE::BSFixedString(resolved->function), arguments, {});
}

void DispatchAll(const std::vector<std::string>& a_udfs, const RE::TESForm* a_self, const std::vector<Value>& a_args)
{
    for (const auto& udf : a_udfs) Dispatch(udf, a_self, a_args);
}

// ---- event sources -----------------------------------------------------------------------------------------------

class HitSink final : public RE::BSTEventSink<RE::TESHitEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESHitEvent& a_event, RE::BSTEventSource<RE::TESHitEvent>*) override
    {
        const auto* target = a_event.target.get();
        const auto* attacker = a_event.cause.get();
        if (!target) return RE::BSEventNotifyControl::kContinue;
        const bool explosion = a_event.usesHitData && a_event.hitData.flags.any(RE::HitData::Flag::kExplosion);
        {
            const std::scoped_lock guard(g_lock);
            if (g_lastHits.size() > 4096) g_lastHits.clear();
            g_lastHits[target->GetFormID()] = { IDOf(attacker), a_event.sourceFormID };
            if (explosion) g_explosionHit = { target->GetFormID(), a_event.hitData.totalDamage };
        }
        DispatchAll(Targets("onhit", { IDOf(target), IDOf(attacker) }), nullptr, { target, attacker });
        if (explosion) DispatchAll(Targets("showoff:onexplosionhit", { IDOf(target), IDOf(attacker) }), nullptr, { target, attacker });
        if (a_event.usesHitData && a_event.hitData.flags.any(RE::HitData::Flag::kCritical)) {
            const auto* weapon = RE::TESForm::GetFormByID(a_event.sourceFormID);
            DispatchAll(Targets(kCriticalHit, { IDOf(target), IDOf(attacker), a_event.sourceFormID }), target, { attacker, weapon });
        }
        return RE::BSEventNotifyControl::kContinue;
    }
};

class DeathSink final : public RE::BSTEventSink<RE::TESDeathEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESDeathEvent& a_event, RE::BSTEventSource<RE::TESDeathEvent>*) override
    {
        // FNV's OnDeath runs as the actor dies; FO4 sends this event as it starts dying and again once dead.
        if (a_event.dead) return RE::BSEventNotifyControl::kContinue;
        const auto* killed = a_event.actorDying.get();
        const auto* killer = a_event.actorKiller.get();
        DispatchAll(Targets("ondeath", { IDOf(killed), IDOf(killer) }), nullptr, { killed, killer });
        return RE::BSEventNotifyControl::kContinue;
    }
};

class EquipSink final : public RE::BSTEventSink<RE::TESEquipEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESEquipEvent& a_event, RE::BSTEventSource<RE::TESEquipEvent>*) override
    {
        const auto* actor = a_event.actor.get();
        const auto* item = RE::TESForm::GetFormByID(a_event.baseObject);
        DispatchAll(Targets(a_event.equipped ? "onactorequip" : "onactorunequip", { IDOf(actor), IDOf(item) }), nullptr, { actor, item });
        return RE::BSEventNotifyControl::kContinue;
    }
};

class TopicSink final : public RE::BSTEventSink<RE::TESTopicInfoEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESTopicInfoEvent& a_event, RE::BSTEventSource<RE::TESTopicInfoEvent>*) override
    {
        if (a_event.eventType != RE::TESTopicInfoEvent::EventType::kBegin || !g_anyHandlers) return RE::BSEventNotifyControl::kContinue;
        const auto* info = RE::TESForm::GetFormByID<RE::TESTopicInfo>(a_event.topicInfoFormID);
        const auto* topic = info ? info->parentTopic : nullptr;
        DispatchAll(Targets(kDialogTopic, { IDOf(topic) }), a_event.speakerRef.get(), { topic });
        return RE::BSEventNotifyControl::kContinue;
    }
};

class ContainerSink final : public RE::BSTEventSink<RE::TESContainerChangedEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESContainerChangedEvent& a_event, RE::BSTEventSource<RE::TESContainerChangedEvent>*) override
    {
        constexpr std::uint32_t kPlayer = 0x14;
        if (a_event.newContainerFormID != kPlayer || !g_anyHandlers) return RE::BSEventNotifyControl::kContinue;
        // FNV notes convert to Fallout 4 holotapes (BGSNote).
        const auto* note = RE::TESForm::GetFormByID(a_event.baseObjectFormID);
        if (note && note->GetFormType() == RE::ENUM_FORM_ID::kNOTE) DispatchAll(Targets(kNoteAdded), nullptr, { note });
        return RE::BSEventNotifyControl::kContinue;
    }
};

class CellSink final : public RE::BSTEventSink<RE::BGSActorCellEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::BGSActorCellEvent& a_event, RE::BSTEventSource<RE::BGSActorCellEvent>*) override
    {
        if (a_event.flags.none(RE::BGSActorCellEvent::CellFlag::kLeave)) {
            const auto* cell = RE::TESForm::GetFormByID(a_event.cellID);
            DispatchAll(Targets("oncellenter", { IDOf(cell) }), nullptr, { cell });
        }
        return RE::BSEventNotifyControl::kContinue;
    }
};

// xNVSE OnActivate: called with the activated reference and the activator ("first" filters the activated one).
class ActivateSink final : public RE::BSTEventSink<RE::TESActivateEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESActivateEvent& a_event, RE::BSTEventSource<RE::TESActivateEvent>*) override
    {
        const auto* activated = a_event.objectActivated.get();
        const auto* activator = a_event.actionRef.get();
        DispatchAll(Targets("onactivate", { IDOf(activated), IDOf(activator) }), nullptr, { activated, activator });
        return RE::BSEventNotifyControl::kContinue;
    }
};

// JIP SetOnQuestStageEventHandler: called with the quest and the stage just set.
class QuestStageSink final : public RE::BSTEventSink<RE::TESQuestStageEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESQuestStageEvent& a_event, RE::BSTEventSource<RE::TESQuestStageEvent>*) override
    {
        if (!g_anyHandlers) return RE::BSEventNotifyControl::kContinue;
        const auto* quest = RE::TESForm::GetFormByID(a_event.questFormID);
        DispatchAll(Targets(kQuestStage, { a_event.questFormID, a_event.stageID }), nullptr, { quest, static_cast<std::int32_t>(a_event.stageID) });
        return RE::BSEventNotifyControl::kContinue;
    }
};

// Fast travel: the marker QueueFastTravel put in the player's queued target, read as the player is positioned, and
// the handlers run once the player is in place.
RE::ObjectRefHandle g_fastTravelMarker;
class PositionSink final : public RE::BSTEventSink<RE::PositionPlayerEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::PositionPlayerEvent& a_event, RE::BSTEventSource<RE::PositionPlayerEvent>*) override
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) return RE::BSEventNotifyControl::kContinue;
        if (a_event.type == RE::PositionPlayerEvent::kPrePositionPlayer) {
            g_fastTravelMarker = player->queuedTargetLoc.fastTravelMarker;
        } else if (a_event.type == RE::PositionPlayerEvent::kFinishPositionPlayer && g_fastTravelMarker) {
            const auto marker = std::exchange(g_fastTravelMarker, {}).get();
            DispatchAll(Targets(kFastTravel), nullptr, { marker.get() });
        }
        return RE::BSEventNotifyControl::kContinue;
    }
};

// Map marker discovery: Fallout 4 counts it in the "Locations Discovered" stat; the markers newly open for travel
// since the last look are the discovered ones.
std::atomic<bool> g_discoverPending{ false };
bool g_markerBaseline = false;
std::unordered_set<std::uint32_t> g_discovered;

class StatsSink final : public RE::BSTEventSink<RE::TESTrackedStatsEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESTrackedStatsEvent& a_event, RE::BSTEventSource<RE::TESTrackedStatsEvent>*) override
    {
        if (pure::Lower(a_event.stat.c_str()) == "locations discovered") g_discoverPending = true;
        return RE::BSEventNotifyControl::kContinue;
    }
};

std::vector<RE::TESObjectREFR*> NewlyDiscoveredMarkers(RE::PlayerCharacter& a_player)
{
    std::vector<RE::TESObjectREFR*> found;
    for (const auto& handle : a_player.currentMapMarkers) {
        const auto marker = handle.get();
        const auto* extra = marker && marker->extraList ? marker->extraList->GetByType<RE::ExtraMapMarker>() : nullptr;
        if (!extra || !extra->mapMarkerData || !extra->mapMarkerData->CanTravelTo()) continue;
        if (g_discovered.insert(marker->GetFormID()).second && g_markerBaseline) found.push_back(marker.get());
    }
    g_markerBaseline = true;
    return found;
}

class MenuSink final : public RE::BSTEventSink<RE::MenuOpenCloseEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent& a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
    {
        if (!g_anyHandlers) return RE::BSEventNotifyControl::kContinue;
        const auto event = a_event.opening ? kMenuOpen : kMenuClose;
        for (const auto code : pure::FnvMenuCodes(a_event.menuName.c_str())) {
            for (const auto& handler : HandlersOf(event))
                if (handler.filters[0] == 0 || handler.filters[0] == static_cast<std::uint32_t>(code)) Dispatch(handler.udf, nullptr, { code });
        }
        return RE::BSEventNotifyControl::kContinue;
    }
};

// Controls: observed in MenuControls' handler list, never consumed.
class ControlObserver final : public RE::BSInputEventUser {
public:
    bool ShouldHandleEvent(const RE::InputEvent* a_event) override
    {
        if (!g_anyHandlers || !a_event || a_event->eventType != RE::INPUT_EVENT_TYPE::kButton) return false;
        const auto* button = a_event->As<RE::ButtonEvent>();
        if (const auto key = button && button->QJustPressed() ? pure::FnvKeyCode(button->device.get() == RE::INPUT_DEVICE::kMouse, button->idCode) : std::nullopt)
            DispatchAll(Targets(std::string(kKeyDownPrefix) + std::to_string(*key)), nullptr, { *key });
        const auto code = button ? pure::FnvControlCode(button->QUserEvent().c_str()) : std::nullopt;
        if (!code) return false;
        const char* event = button->QJustPressed() ? "oncontroldown:" : button->QReleased() ? "oncontrolup:" : nullptr;
        if (event) DispatchAll(Targets(std::string(event) + std::to_string(*code)), nullptr, { *code });
        return false;
    }
};
ControlObserver g_controls;

// ---- per-frame and impact hooks ----------------------------------------------------------------------------------

std::unordered_map<std::uint32_t, bool> g_questRunning;
std::unordered_map<std::uint64_t, float> g_limbHealth;

std::unordered_map<std::uint64_t, bool> g_questCompleted;
std::unordered_map<std::uint32_t, bool> g_objectiveDisplayed;
std::unordered_set<std::uint32_t> g_objectiveStoppedSeen;
int g_objectiveFrames = 0;

// FNV's JG OnCompleteQuest / OnFailQuest: the quest's completed / failed flag turning on.
void PollQuestCompletion()
{
    const std::array<std::pair<std::string_view, RE::QuestFlag>, 2> kinds{ { { kQuestComplete, RE::QuestFlag::kCompleted }, { kQuestFail, RE::QuestFlag::kFailed } } };
    for (const auto& [event, flag] : kinds) {
        for (const auto& handler : HandlersOf(event)) {
            const auto* quest = handler.filters[0] ? RE::TESForm::GetFormByID<RE::TESQuest>(handler.filters[0]) : nullptr;
            if (!quest) continue;
            const bool done = (quest->data.flags & static_cast<std::uint16_t>(flag)) != 0;
            const auto [seen, first] = g_questCompleted.try_emplace((static_cast<std::uint64_t>(flag) << 32) | quest->GetFormID(), done);
            if (first || seen->second == done) continue;
            seen->second = done;
            if (done) Dispatch(handler.udf, nullptr, { quest });
        }
    }
}

// ShowOff's OnDisplayObjective: an objective's displayed state turning on. shortcut: polled twice a second, not hooked
// at SetObjectiveDisplayed; upgrade when a mod needs the exact frame.
void PollObjectives()
{
    if (!Subscribed(kObjectiveDisplayed) || ++g_objectiveFrames < 30) return;
    g_objectiveFrames = 0;
    auto* data = RE::TESDataHandler::GetSingleton();
    if (!data) return;
    const bool baseline = g_objectiveDisplayed.empty();
    for (auto* quest : data->GetFormArray<RE::TESQuest>()) {
        if (!quest) continue;
        // A stopped quest is walked once (its baseline); it is walked again whenever it runs.
        const bool running = (quest->data.flags & static_cast<std::uint16_t>(RE::QuestFlag::kEnabled)) != 0;
        if (!running && g_objectiveStoppedSeen.contains(quest->GetFormID())) continue;
        if (!running) g_objectiveStoppedSeen.insert(quest->GetFormID());
        for (const auto* objective : quest->objectives) {
            if (!objective) continue;
            const bool shown = (objective->state & 1) != 0;
            const auto key = (quest->GetFormID() << 8) ^ objective->index;
            const auto [seen, first] = g_objectiveDisplayed.try_emplace(key, shown);
            if (!first && seen->second == shown) continue;
            seen->second = shown;
            if (shown && !baseline)
                DispatchAll(Targets(kObjectiveDisplayed), nullptr, { quest, static_cast<std::int32_t>(objective->index) });
        }
    }
}

void PollQuests()
{
    PollQuestCompletion();
    PollObjectives();
    for (const auto event : { kQuestStart, kQuestStop }) {
        for (const auto& handler : HandlersOf(event)) {
            // shortcut: only quest-filtered registrations are watched.
            const auto* quest = handler.filters[0] ? RE::TESForm::GetFormByID<RE::TESQuest>(handler.filters[0]) : nullptr;
            if (!quest) continue;
            const bool running = (quest->data.flags & static_cast<std::uint16_t>(RE::QuestFlag::kEnabled)) != 0;
            const auto [seen, first] = g_questRunning.try_emplace(quest->GetFormID(), running);
            if (first || seen->second == running) continue;
            seen->second = running;
            for (const auto start : { true, false }) {
                if (start != running) continue;
                for (const auto& target : HandlersOf(start ? kQuestStart : kQuestStop))
                    if (target.filters[0] == quest->GetFormID()) Dispatch(target.udf, nullptr, { quest });
            }
        }
    }
}

void PollLimbs(RE::PlayerCharacter& a_player)
{
    const auto handlers = HandlersOf(kCrippledLimb);
    if (handlers.empty()) return;
    auto* values = RE::ActorValue::GetSingleton();
    if (!values) return;
    const std::array<RE::ActorValueInfo*, 7> limbs{ values->perceptionCondition, values->enduranceCondition, values->leftAttackCondition,
        values->rightAttackCondition, values->leftMobiltyCondition, values->rightMobilityCondition, values->brainCondition };
    std::vector<RE::Actor*> actors{ &a_player };
    for (const auto& handler : handlers) {
        auto* actor = handler.filters[0] ? RE::TESForm::GetFormByID<RE::Actor>(handler.filters[0]) : nullptr;
        if (actor && std::ranges::find(actors, actor) == actors.end()) actors.push_back(actor);
    }
    for (auto* actor : actors) {
        for (std::uint32_t limb = 0; limb < limbs.size(); ++limb) {
            if (!limbs[limb]) continue;
            const float now = actor->GetActorValue(*limbs[limb]);
            const auto key = (static_cast<std::uint64_t>(actor->GetFormID()) << 8) | limb;
            const auto [seen, first] = g_limbHealth.try_emplace(key, now);
            const float before = std::exchange(seen->second, now);
            if (first || !pure::LimbCrippled(before, now)) continue;
            for (const auto& handler : handlers)
                if (AcceptsActor(handler.filters[0], actor)) Dispatch(handler.udf, actor, { static_cast<std::int32_t>(limb) });
        }
    }
}

// Play groups: the animation graph events of every actor pass BSAnimationGraphManager::ProcessEvent (one vtable);
// holderID is the actor for an actor's graph. The slot is swapped (not detoured), as FusionFramework's bows do,
// each patch chaining through the value it read.
using GraphProcess_t = RE::BSEventNotifyControl (*)(RE::BSAnimationGraphManager*, const RE::BSAnimationGraphEvent&, RE::BSTEventSource<RE::BSAnimationGraphEvent>*);
GraphProcess_t g_graphProcess = nullptr;
std::atomic<bool> g_wantGraphHook{ false };

RE::Actor* GraphActor(std::uint64_t a_holder)
{
    auto* player = RE::PlayerCharacter::GetSingleton();
    if (player && reinterpret_cast<std::uint64_t>(player) == a_holder) return player;
    if (auto* lists = RE::ProcessLists::GetSingleton()) {
        for (const auto& handle : lists->highActorHandles) {
            const auto actor = handle.get();
            if (actor && reinterpret_cast<std::uint64_t>(actor.get()) == a_holder) return actor.get();
        }
    }
    return nullptr;
}

RE::BSEventNotifyControl GraphProcess(RE::BSAnimationGraphManager* a_manager, const RE::BSAnimationGraphEvent& a_event, RE::BSTEventSource<RE::BSAnimationGraphEvent>* a_source)
{
    const auto subs = g_anyHandlers ? g_subscriptions.load() : nullptr;
    if (subs && pure::ContainsLower(subs->graphTags, a_event.tag.c_str())) {
        const auto tag = pure::Lower(a_event.tag.c_str());
        const auto groups = HandlersOf(std::string(kPlayGroupPrefix) + tag);
        const auto actions = HandlersOf(std::string(kAnimActionPrefix) + tag);
        if (!groups.empty() || !actions.empty()) {
            if (auto* actor = GraphActor(a_event.holderID)) {
                for (const auto& handler : groups)
                    if (AcceptsActor(handler.filters[0], actor)) Dispatch(handler.udf, actor, {});
                for (const auto& handler : actions)
                    if (AcceptsActor(handler.filters[0], actor)) Dispatch(handler.udf, actor, { static_cast<std::int32_t>(handler.filters[1]) });
            }
        }
    }
    return g_graphProcess(a_manager, a_event, a_source);
}

void InstallGraphHook(RE::PlayerCharacter& a_player)
{
    if (g_graphProcess || !g_wantGraphHook) return;
    RE::BSTSmartPointer<RE::BSAnimationGraphManager> manager;
    if (!a_player.GetAnimationGraphManagerImpl(manager) || !manager) return;
    auto* table = *reinterpret_cast<std::uintptr_t**>(manager.get());
    g_graphProcess = reinterpret_cast<GraphProcess_t>(table[1]);
    REL::WriteSafeData(reinterpret_cast<std::uintptr_t>(&table[1]), reinterpret_cast<std::uintptr_t>(&GraphProcess));
    spdlog::info("Fusion:JIP play-group handlers: animation graph hook installed");
}

// After PlayerCharacter::Update: once a frame while the game runs.
void PlayerUpdate(RE::PlayerCharacter* a_this, float)
{
    if (!g_anyHandlers || !a_this) return;
    PollQuests();
    PollLimbs(*a_this);
    InstallGraphHook(*a_this);
    if (!g_markerBaseline || g_discoverPending.exchange(false)) {
        const auto markers = NewlyDiscoveredMarkers(*a_this);
        for (auto* marker : markers) DispatchAll(Targets(kLocationDiscover), nullptr, { marker });
    }
}

using OnIdle_t = void (*)(RE::Main*);
OnIdle_t g_onIdle = nullptr;

// Main::OnIdle: every frame, in menus too (the Pip-Boy included), unlike the player update.
void OnIdle(RE::Main* a_this)
{
    g_onIdle(a_this);
    if (!g_anyHandlers || (!Subscribed("mainloop") && !Subscribed(kRenderUpdate))) return;
    auto* player = RE::PlayerCharacter::GetSingleton();
    auto* ui = RE::UI::GetSingleton();
    if (!player || !player->parentCell || !ui || fusionui::fo4::menurefs::IsOpen("LoadingMenu")) return;
    const bool inMenu = ui->menuMode != 0;
    std::vector<std::string> due;
    std::vector<std::string> renders;
    {
        const std::scoped_lock guard(g_lock);
        due = pure::DueCallbacks(g_mainLoop, inMenu);
        for (const auto& handler : g_handlers)
            if (handler.event == kRenderUpdate && pure::RenderUpdateRuns(handler.modeFlag, inMenu)) renders.push_back(handler.udf);
    }
    DispatchAll(due, nullptr, {});
    DispatchAll(renders, nullptr, {});
}

using SetupSpecialIdle_t = bool (*)(RE::AIProcess*, RE::Actor*, std::int32_t, RE::TESIdleForm*, bool, RE::TESObjectREFR*);
SetupSpecialIdle_t g_setupSpecialIdle = nullptr;

// AIProcess::SetupSpecialIdle: a special idle starting is FNV's anim action 13 (Wait_For_Special_Idle).
bool SetupSpecialIdle(RE::AIProcess* a_this, RE::Actor* a_actor, std::int32_t a_action, RE::TESIdleForm* a_idle, bool a_test, RE::TESObjectREFR* a_target)
{
    const bool started = g_setupSpecialIdle(a_this, a_actor, a_action, a_idle, a_test, a_target);
    if (started && g_anyHandlers && a_actor) {
        for (const auto& handler : HandlersOf(std::string(kAnimActionPrefix) + pure::Lower(pure::kSpecialIdleTag)))
            if (AcceptsActor(handler.filters[0], a_actor)) Dispatch(handler.udf, a_actor, { static_cast<std::int32_t>(handler.filters[1]) });
    }
    return started;
}

std::mutex g_impactLock;
std::unordered_set<std::uint32_t> g_impacted;

void OnImpact(RE::Projectile* a_projectile)
{
    if (!g_anyHandlers || !a_projectile) return;
    {
        // JIP reports a projectile's impact once; beams and flames add one impact after another.
        const std::scoped_lock guard(g_impactLock);
        if (g_impacted.size() > 4096) g_impacted.clear();
        if (!g_impacted.insert(a_projectile->GetFormID()).second) return;
    }
    const auto* base = a_projectile->GetObjectReference();
    DispatchAll(Targets(kProjectileImpact, { IDOf(base) }), a_projectile, {});
}

// Projectile::AddImpact(const ImpactCreation&), vtable 0xE4 of every projectile class on OG and AE.
template <std::size_t I>
struct AddImpactHook
{
    using Fn = std::uint32_t (*)(RE::Projectile*, const void*);
    static inline Fn original = nullptr;
    static std::uint32_t Thunk(RE::Projectile* a_this, const void* a_creation)
    {
        const auto result = original(a_this, a_creation);
        OnImpact(a_this);
        return result;
    }
    static void Install(REL::ID a_vtable)
    {
        REL::Relocation<std::uintptr_t> vtable{ a_vtable };
        original = reinterpret_cast<Fn>(vtable.write_vfunc(0xE4, &Thunk));
    }
};

// Each stack of a_item in a_container with the item's FNV full health (an armor's health, else 100) and whether it is worn.
template <class F>
void ForStacks(RE::TESObjectREFR* a_container, const RE::TESForm* a_item, F&& a_visit)
{
    auto* list = a_container && a_item ? a_container->inventoryList : nullptr;
    if (!list) return;
    RE::BSAutoWriteLock lock(list->rwLock);
    for (auto& item : list->data) {
        if (item.object != a_item) continue;
        const auto* armor = item.object->As<RE::TESObjectARMO>();
        const float full = armor && armor->armorData.health > 0 ? static_cast<float>(armor->armorData.health) : 100.0F;
        for (auto* stack = item.stackData.get(); stack; stack = stack->nextStack.get()) a_visit(*stack, full, stack->IsEquipped());
    }
}

}  // namespace

bool SetHandler(std::string_view a_event, std::string_view a_udf, bool a_add, const std::array<std::uint32_t, 3>& a_filters, int a_modeFlag)
{
    if (a_udf.empty() || a_event.empty()) return false;
    const auto event = pure::Lower(a_event);
    if (a_add && (event.starts_with(kPlayGroupPrefix) || event.starts_with(kAnimActionPrefix))) g_wantGraphHook = true;
    const std::scoped_lock guard(g_lock);
    const bool changed = a_add ? pure::Add(g_handlers, { std::string(a_event), std::string(a_udf), a_filters, 1, a_modeFlag })
                               : pure::Remove(g_handlers, a_event, a_udf, a_filters);
    Refresh();
    return changed;
}

bool SetMainLoopCallback(std::string_view a_udf, bool a_add, int a_callDelay, int a_modeFlag)
{
    if (a_udf.empty()) return false;
    const std::scoped_lock guard(g_lock);
    const bool changed = a_add ? pure::Add(g_mainLoop, { "mainloop", std::string(a_udf), {}, std::max(a_callDelay, 1), a_modeFlag })
                               : pure::Remove(g_mainLoop, "mainloop", a_udf);
    Refresh();
    return changed;
}

RE::TESObjectREFR* LastHitAttacker(const RE::TESObjectREFR* a_target)
{
    if (!a_target) return nullptr;
    const std::scoped_lock guard(g_lock);
    const auto found = g_lastHits.find(a_target->GetFormID());
    return found == g_lastHits.end() ? nullptr : RE::TESForm::GetFormByID<RE::TESObjectREFR>(found->second.attacker);
}

RE::TESForm* LastHitWeapon(const RE::TESObjectREFR* a_target)
{
    if (!a_target) return nullptr;
    const std::scoped_lock guard(g_lock);
    const auto found = g_lastHits.find(a_target->GetFormID());
    return found == g_lastHits.end() ? nullptr : RE::TESForm::GetFormByID(found->second.weapon);
}

void Install()
{
    if (settingspage::FrameworkLoaded()) fusionframework::player::OnUpdate(100, &PlayerUpdate);
    else spdlog::warn("FusionFramework.dll not loaded; Fusion:NVSE player update handlers do not run");
    if (!fusionframework::hooks::Install({ RE::ID::Main::OnIdle, reinterpret_cast<void*>(&OnIdle), reinterpret_cast<void**>(&g_onIdle) }, "Fusion:NVSE main loop")) {
        spdlog::error("Fusion:NVSE Main::OnIdle hook unavailable; main-loop callbacks and render updates do not run");
    }
    if (!fusionframework::hooks::Install({ ids::AIProcessSetupSpecialIdle, reinterpret_cast<void*>(&SetupSpecialIdle), reinterpret_cast<void**>(&g_setupSpecialIdle) },
            "Fusion:JIP special idle")) {
        spdlog::error("Fusion:JIP AIProcess::SetupSpecialIdle hook unavailable; anim action 13 handlers do not run");
    }
    AddImpactHook<0>::Install(RE::VTABLE::Projectile[0]);
    AddImpactHook<1>::Install(RE::VTABLE::MissileProjectile[0]);
    AddImpactHook<2>::Install(RE::VTABLE::ArrowProjectile[0]);
    AddImpactHook<3>::Install(RE::VTABLE::GrenadeProjectile[0]);
    AddImpactHook<4>::Install(RE::VTABLE::BeamProjectile[0]);
    AddImpactHook<5>::Install(RE::VTABLE::FlameProjectile[0]);
    AddImpactHook<6>::Install(RE::VTABLE::ConeProjectile[0]);
    AddImpactHook<7>::Install(RE::VTABLE::BarrierProjectile[0]);
}

void OnMessage(const F4SE::MessagingInterface::Message& a_message)
{
    using Message = F4SE::MessagingInterface;
    switch (a_message.type) {
    case Message::kGameDataReady: {
        static bool registered = false;
        if (std::exchange(registered, true)) return;
        static HitSink hits;
        static DeathSink deaths;
        static EquipSink equips;
        static TopicSink topics;
        static ContainerSink containers;
        static CellSink cells;
        static PositionSink positions;
        static StatsSink stats;
        static MenuSink menus;
        static ActivateSink activations;
        static QuestStageSink questStages;
        if (auto* source = RE::TESActivateEvent::GetEventSource()) source->RegisterSink(&activations);
        if (auto* source = RE::TESQuestStageEvent::GetEventSource()) source->RegisterSink(&questStages);
        if (auto* ui = RE::UI::GetSingleton()) ui->RegisterSink<RE::MenuOpenCloseEvent>(&menus);
        if (auto* source = RE::TESHitEvent::GetEventSource()) source->RegisterSink(&hits);
        if (auto* source = RE::TESDeathEvent::GetEventSource()) source->RegisterSink(&deaths);
        if (auto* source = RE::TESEquipEvent::GetEventSource()) source->RegisterSink(&equips);
        if (auto* source = RE::TESTopicInfoEvent::GetEventSource()) source->RegisterSink(&topics);
        if (auto* source = RE::TESContainerChangedEvent::GetEventSource()) source->RegisterSink(&containers);
        if (auto* player = RE::PlayerCharacter::GetSingleton()) {
            static_cast<RE::BSTEventSource<RE::BGSActorCellEvent>*>(player)->RegisterSink(&cells);
            static_cast<RE::BSTEventSource<RE::PositionPlayerEvent>*>(player)->RegisterSink(&positions);
        } else {
            spdlog::error("Fusion:NVSE events: no player; OnCellEnter and fast travel handlers see nothing");
        }
        using sink_t = void (*)(RE::BSTEventSink<RE::TESTrackedStatsEvent>*);
        static REL::Relocation<sink_t> registerStats{ ids::TrackedStatsRegisterSink };
        registerStats(&stats);
        // Unguarded here, a missing FusionFramework.dll raises the delay-load exception on the game data thread.
        if (settingspage::FrameworkLoaded()) fusionframework::input::Register(&g_controls);
        else spdlog::warn("FusionFramework.dll not loaded; Fusion:NVSE control handlers do not run");
        break;
    }
    case Message::kPreLoadGame:
        ClearResolved();
        g_loadingSave = a_message.data && a_message.dataLen ? std::string(static_cast<const char*>(a_message.data), a_message.dataLen) : std::string();
        break;
    case Message::kPostLoadGame: {
        ClearResolved();
        std::vector<std::string> udfs;
        {
            const std::scoped_lock guard(g_lock);
            g_loadedAsked.clear();
            g_discovered.clear();
            g_objectiveDisplayed.clear();
            g_objectiveStoppedSeen.clear();
            g_markerBaseline = false;
            udfs = pure::Targets(g_handlers, "loadgame");
        }
        // F4SE passes the save's file name, with its extension; NVSE's LoadGame handler gets the name alone.
        auto name = std::string(g_loadingSave.c_str());
        if (const auto dot = name.rfind('.'); dot != std::string::npos) name.erase(dot);
        DispatchAll(udfs, nullptr, { name });
        break;
    }
    case Message::kNewGame: {
        ClearResolved();
        const std::scoped_lock guard(g_lock);
        g_loadedAsked.clear();
        g_discovered.clear();
        g_objectiveDisplayed.clear();
        g_objectiveStoppedSeen.clear();
        g_markerBaseline = false;
        break;
    }
    default:
        break;
    }
}

// GetVariable / SetVariable / HasVariable: the first variable named a_name in the scripts bound to a_form (the
// converted FNV variables keep their names; an auto property is read through its "::Name_var").
template <class F>
bool ForVariable(RE::TESForm* a_form, std::string_view a_name, F&& a_visit)
{
    const auto vm = VM();
    if (!vm || !a_form || a_name.empty()) return false;
    auto& policy = vm->GetObjectHandlePolicy();
    const auto handle = policy.GetHandleForObject(static_cast<std::uint32_t>(a_form->GetFormType()), a_form);
    if (handle == policy.EmptyHandle()) return false;
    const auto wanted = pure::Lower(a_name);
    const auto property = "::" + wanted + "_var";
    bool found = false;
    vm->ForEachBoundObject(handle, [&](RE::BSScript::Object* a_script) {
        std::vector<const RE::BSScript::ObjectTypeInfo*> chain;
        for (const auto* type = a_script ? a_script->GetTypeInfo() : nullptr; type; type = type->GetParent()) chain.insert(chain.begin(), type);
        std::uint32_t index = 0;
        for (const auto* type : chain) {
            const auto* variables = type->GetVariableIter();
            for (std::uint32_t i = 0; i < type->GetNumVariables(); ++i, ++index) {
                const auto name = pure::Lower(variables[i].name.c_str());
                if (name != wanted && name != property) continue;
                if constexpr (std::is_invocable_v<F, Variable&, const RE::BSScript::TypeInfo&>) a_visit(a_script->variables[index], variables[i].type);
                else a_visit(a_script->variables[index]);
                found = true;
                return RE::BSContainer::ForEachResult::kStop;
            }
        }
        return RE::BSContainer::ForEachResult::kContinue;
    });
    return found;
}

float NumberOf(const Variable& a_value)
{
    if (a_value.is<std::int32_t>()) return static_cast<float>(RE::BSScript::get<std::int32_t>(a_value));
    if (a_value.is<float>()) return RE::BSScript::get<float>(a_value);
    if (a_value.is<bool>()) return RE::BSScript::get<bool>(a_value) ? 1.0F : 0.0F;
    return 0.0F;
}

// The variable's form when it holds a script object bound to one; null for None or a non-form object.
RE::TESForm* FormOf(const Variable& a_value)
{
    if (!a_value.is<RE::BSScript::Object>()) return nullptr;
    const auto object = RE::BSScript::get<RE::BSScript::Object>(a_value);
    const auto vm = VM();
    if (!object || !vm) return nullptr;
    const auto handle = object->GetHandle();
    auto* form = RE::TESForm::GetFormByID(static_cast<std::uint32_t>(handle));
    if (!form || !vm->GetObjectHandlePolicy().HandleIsType(std::to_underlying(form->GetFormType()), handle)) return nullptr;
    return form;
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    using S = std::string;

    vm.BindNativeMethod(kScript, "GetGameLoaded", +[](Global, S a_script) -> std::int32_t {
        const std::scoped_lock guard(g_lock);
        return pure::FirstAsk(g_loadedAsked, a_script) ? 1 : 0;
    });
    vm.BindNativeMethod(kScript, "GetGameRestarted", +[](Global, S a_script) -> std::int32_t {
        const std::scoped_lock guard(g_lock);
        return pure::FirstAsk(g_restartedAsked, a_script) ? 1 : 0;
    });
    vm.BindNativeMethod(kScript, "SetEventHandler", +[](Global, S a_event, S a_udf, RE::TESForm* a_first, RE::TESForm* a_second) {
        return SetHandler(a_event, a_udf, true, { IDOf(a_first), IDOf(a_second), 0 });
    });
    vm.BindNativeMethod(kScript, "RemoveEventHandler", +[](Global, S a_event, S a_udf, RE::TESForm* a_first, RE::TESForm* a_second) {
        return SetHandler(a_event, a_udf, false, { IDOf(a_first), IDOf(a_second), 0 });
    });
    // xNVSE DispatchEventAlt: the handlers SetEventHandler registered for a mod-defined event, with no arguments.
    vm.BindNativeMethod(kScript, "DispatchEventAlt", +[](Global, S a_event) { DispatchAll(Targets(a_event), nullptr, {}); });
    // ShowOff GetExplosionHitDamage / SetExplosionHitDamage, for a "ShowOff:OnExplosionHit" handler. Fallout 4 reports the
    // hit after its damage is applied, so a changed damage is made up on the target's health (the difference restored or taken).
    vm.BindNativeMethod(kScript, "GetExplosionHitDamage", +[](Global) {
        const std::scoped_lock guard(g_lock);
        return g_explosionHit.damage;
    });
    vm.BindNativeMethod(kScript, "SetExplosionHitDamage", +[](Global, float a_damage) {
        ExplosionHit hit;
        {
            const std::scoped_lock guard(g_lock);
            hit = g_explosionHit;
            g_explosionHit.damage = std::max(a_damage, 0.0F);
        }
        auto* actor = hit.target ? RE::TESForm::GetFormByID<RE::Actor>(hit.target) : nullptr;
        const auto* health = RE::TESForm::GetFormByID<RE::ActorValueInfo>(kHealthAV);
        if (!actor || !health || actor->IsDead(false)) return;
        const float change = hit.damage - std::max(a_damage, 0.0F);
        if (change > 0.0F) actor->RestoreActorValue(*health, change);
        else if (change < 0.0F) actor->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kDamage, *health, change);
    });

    // Ported `foreach item <- container` loops: the item is a base form, so item-health reads go through the
    // container's stacks (lib-d's SetCurrentHealth takes an item reference instead).
    vm.BindNativeMethod(kScript, "GetInventoryItemHealth", +[](Global, RE::TESObjectREFR* a_container, RE::TESForm* a_item) -> float {
        std::optional<float> fraction;
        float full = 100.0F;
        ForStacks(a_container, a_item, [&](RE::BGSInventoryItem::Stack& a_stack, float a_full, bool a_worn) {
            full = a_full;
            if (fraction && !a_worn) return;
            const float health = a_stack.extra ? a_stack.extra->GetHealthPerc() : 1.0F;
            fraction = health < 0.0F ? 1.0F : health;  // no ExtraHealth: undamaged
        });
        return fraction ? std::clamp(*fraction, 0.0F, 1.0F) * full : 0.0F;
    });
    vm.BindNativeMethod(kScript, "SetInventoryItemHealth", +[](Global, RE::TESObjectREFR* a_container, RE::TESForm* a_item, float a_health) {
        RE::BGSInventoryItem::Stack* first = nullptr;
        bool set = false;
        float full = 100.0F;
        ForStacks(a_container, a_item, [&](RE::BGSInventoryItem::Stack& a_stack, float a_full, bool a_worn) {
            full = a_full;
            if (!first && a_stack.extra) first = &a_stack;
            if (a_worn && a_stack.extra) {
                a_stack.extra->SetHealthPerc(std::clamp(a_health / full, 0.0F, 1.0F));
                set = true;
            }
        });
        if (!set && first) {
            first->extra->SetHealthPerc(std::clamp(a_health / full, 0.0F, 1.0F));
            set = true;
        }
        return set;
    });
    vm.BindNativeMethod(kScript, "GetVariable", +[](Global, RE::TESForm* a_form, S a_name) -> float {
        float value = 0.0F;
        ForVariable(a_form, a_name, [&](Variable& a_variable) { value = NumberOf(a_variable); });
        return value;
    });
    vm.BindNativeMethod(kScript, "HasVariable", +[](Global, RE::TESForm* a_form, S a_name) {
        return ForVariable(a_form, a_name, [](Variable&) {});
    });
    vm.BindNativeMethod(kScript, "SetVariable", +[](Global, RE::TESForm* a_form, S a_name, float a_value) {
        bool set = false;
        ForVariable(a_form, a_name, [&](Variable& a_variable) {
            if (a_variable.is<std::int32_t>()) a_variable = static_cast<std::int32_t>(a_value);
            else if (a_variable.is<float>()) a_variable = a_value;
            else if (a_variable.is<bool>()) a_variable = a_value != 0.0F;
            else return;
            set = true;
        });
        return set;
    });
    // Object-typed variables (FNV ref variables): False when akForm's scripts have no such variable, it is not an
    // object variable, or akValue is not a form of the variable's declared type.
    vm.BindNativeMethod(kScript, "GetVariableForm", +[](Global, RE::TESForm* a_form, S a_name) -> RE::TESForm* {
        RE::TESForm* value = nullptr;
        ForVariable(a_form, a_name, [&](Variable& a_variable) { value = FormOf(a_variable); });
        return value;
    });
    vm.BindNativeMethod(kScript, "SetVariableForm", +[](Global, RE::TESForm* a_form, S a_name, RE::TESForm* a_value) {
        bool set = false;
        ForVariable(a_form, a_name, [&](Variable& a_variable, const RE::BSScript::TypeInfo& a_type) {
            const auto vm = VM();
            if (!vm || !a_type.IsObject()) return;
            const auto* declared = static_cast<RE::BSScript::ObjectTypeInfo*>(a_type.GetComplexType());
            if (!a_value) {
                a_variable = nullptr;
                set = true;
            } else if (declared && IsA(*vm, *a_value, declared->name.c_str())) {
                set = fusionframework::papyrus::PackForm(*vm, static_cast<std::uint32_t>(a_value->GetFormType()), a_value, a_variable);
            }
        });
        return set;
    });
    return true;
}
}
