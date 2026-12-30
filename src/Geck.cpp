#include "pch.h"

#include "GameIDs.h"
#include "Geck.h"
#include "GeckGreet.h"
#include "EditorIdCache.h"
#include "GeckPure.h"
#include "Settings.h"

#include "fusionframework/CoSave.h"
#include "fusionframework/Hooks.h"
#include "fusionframework/PapyrusCompat.h"
#include "fusionframework/PlayerUpdate.h"
#include "fusionframework/Task.h"

#include <array>
#include <atomic>
#include <format>
#include <initializer_list>
#include <map>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <unordered_set>

// Natives are bound non-tasklet unless noted: the VM runs them on the main thread, where the script compiler, the
// condition functions and the engine calls below expect to be called.
namespace fusionpapyrus::geck {
namespace {
using Global = std::monostate;
using UserFlag = RE::UserEvents::USER_EVENT_FLAG;
using OtherFlag = RE::OtherInputEvents::OTHER_EVENT_FLAG;
constexpr auto kSender = RE::UserEvents::SENDER_ID::kScript;
constexpr std::uint32_t kRecordVersion = 1;
constexpr std::uint32_t kChallengeRecord = 'CHAL';
constexpr std::uint32_t kChargenRecord = 'CGEN';
constexpr std::uint32_t kControlsRecord = 'PCTL';
constexpr std::uint32_t kIgnoreCrimeRecord = 'ICRM';
constexpr std::uint32_t kQuestDelayRecord = 'QDLY';
constexpr std::uint32_t kSayToDoneRecord = 'STDN';
constexpr std::uint32_t kLineRecord = 'LINE';
constexpr std::uint32_t kDispositionRecord = 'DISP';
constexpr std::uint32_t kQuestObjectRecord = 'QOBJ';
constexpr std::uint32_t kFatigueRecord = 'FATG';
constexpr std::uint32_t kNoActivationSoundRecord = 'NOAS';
constexpr std::uint32_t kTalkRecord = 'TALK';
constexpr std::uint32_t kScriptPackageFlag = 0x4000;
constexpr std::uint32_t kMustCompleteFlag = 0x4;

// ---- FO4's own script commands ---------------------------------------------------------------------------------

// FO4 keeps the GECK script command table; its condition functions take (params, param1, param2, result) with the
// subject as the action reference (Script::GetInZoneConditionFunction, IsInCritStageConditionFunction).
float Condition(RE::TESObjectREFR* subject, const RE::BSFixedString& function, void* param1, void* param2)
{
    if (!subject || !function.c_str()) return 0.0F;
    // The engine only runs conditions on actors it has given an AIProcess; its actor condition functions read
    // currentProcess unchecked (IsAttacking -> AIProcess::GetEquippedItemArrayLock crashed on a cell-less FNV actor).
    if (const auto* actor = subject->As<RE::Actor>(); actor && !actor->currentProcess) return 0.0F;
    const auto* command = RE::SCRIPT_FUNCTION::LocateScriptCommand(function.c_str());
    if (!command || !command->conditionFunction) {
        spdlog::warn("Fusion:Geck: FO4 has no condition function {}", function.c_str());
        return 0.0F;
    }
    RE::ConditionCheckParams params;
    params.actionRef = subject;
    float result{};
    command->conditionFunction(params, param1, param2, result);
    return result;
}

float Eval(Global, RE::TESObjectREFR* subject, RE::BSFixedString function, RE::TESForm* param1, RE::TESForm* param2)
{
    return Condition(subject, function, param1, param2);
}

float EvalInt(Global, RE::TESObjectREFR* subject, RE::BSFixedString function, std::int32_t param1, std::int32_t param2)
{
    return Condition(subject, function, reinterpret_cast<void*>(static_cast<std::intptr_t>(param1)),
        reinterpret_cast<void*>(static_cast<std::intptr_t>(param2)));
}

// Compiles the line into a temporary SCPT and runs it on the reference, as the console does with a typed line. Not with
// Script::CompileAndRun: that runs it in console mode, where commands report to the console, which scripts never did.
void Run(Global, RE::TESObjectREFR* self, RE::BSFixedString line)
{
    if (!line.c_str() || !*line.c_str()) return;
    auto* factory = RE::ConcreteFormFactory<RE::Script>::GetFormFactory();
    auto* script = factory ? factory->Create() : nullptr;
    if (!script) {
        spdlog::error("Fusion:Geck: no SCPT form factory; '{}' not run", line.c_str());
        return;
    }
    RE::ScriptCompiler compiler;
    script->SetText(line.c_str());
    using CompileFn = bool (*)(RE::Script*, RE::ScriptCompiler*, RE::COMPILER_NAME, RE::TESObjectREFR*);
    using RunFn = bool (*)(RE::Script*, RE::TESObjectREFR*, RE::ScriptLocals*, RE::TESObjectREFR*, bool);
    static REL::Relocation<CompileFn> compile{ ids::ScriptCompilePartialScript };
    static REL::Relocation<RunFn> run{ ids::ScriptRun };
    if (compile(script, &compiler, RE::COMPILER_NAME::kSystemWindow, self)) run(script, self, nullptr, nullptr, true);
    delete script;
}

// A Papyrus string literal cannot hold a quote for every compiler, so the line is built here.
void EssentialDeathReload(Global, RE::BSFixedString message)
{
    Run({}, nullptr, std::format("EssentialDeathReload \"{}\"", message.c_str() ? message.c_str() : ""));
}

RE::BSFixedString Arg(Global, RE::TESForm* form)
{
    return form ? std::format("{:08X}", form->GetFormID()) : "0";
}

// ---- Challenges and chargen (state FO4 does not keep) ----------------------------------------------------------

std::mutex stateLock;
pure::Challenges challenges;
bool inChargen{};

void IncrementScriptedChallenge(Global, RE::BSFixedString name, std::int32_t amount)
{
    const std::scoped_lock guard(stateLock);
    challenges[pure::ChallengeKey(name.c_str())].count += amount;
}

void UnlockChallenge(Global, RE::BSFixedString name)
{
    const std::scoped_lock guard(stateLock);
    challenges[pure::ChallengeKey(name.c_str())].completed = true;
}

bool GetChallengeCompleted(Global, RE::BSFixedString name)
{
    const std::scoped_lock guard(stateLock);
    const auto found = challenges.find(pure::ChallengeKey(name.c_str()));
    return found != challenges.end() && found->second.completed;
}

void RemoveRecurringFromChallenge(Global, RE::BSFixedString name)
{
    const std::scoped_lock guard(stateLock);
    challenges[pure::ChallengeKey(name.c_str())].recurringRemoved = true;
}

void RecordInChargen(Global, bool chargen)
{
    const std::scoped_lock guard(stateLock);
    inChargen = chargen;
}

bool GetInCharGen(Global)
{
    const std::scoped_lock guard(stateLock);
    return inChargen;
}

// ---- Engine reads ------------------------------------------------------------------------------------------------

// Script::IsImageSpaceActiveFunction: an instance in TES::activeImageSpaceModifiers whose form is the modifier.
bool IsImageSpaceActive(Global, RE::TESImageSpaceModifier* modifier)
{
    auto* tes = RE::TES::GetSingleton();
    if (!tes || !modifier) return false;
    for (const auto& instance : tes->activeImageSpaceModifiers) {
        const auto* form = instance ? instance->IsForm() : nullptr;
        if (form && form->imageSpaceMod == modifier) return true;
    }
    return false;
}

bool GetForceSneak(Global, RE::Actor* actor)
{
    return actor && static_cast<RE::ActorState*>(actor)->forceSneak;
}

bool GetForceRun(Global, RE::Actor* actor)
{
    return actor && static_cast<RE::ActorState*>(actor)->forceRun;
}

// Script::GetParentRefFunction reads TESObjectREFR::GetEnableStateParent.
RE::TESObjectREFR* GetParentRef(Global, RE::TESObjectREFR* ref)
{
    if (!ref) return nullptr;
    using GetEnableStateParentFn = RE::ObjectRefHandle* (*)(const RE::TESObjectREFR*, RE::ObjectRefHandle*);
    static REL::Relocation<GetEnableStateParentFn> getEnableStateParent{ ids::GetEnableStateParent };
    RE::ObjectRefHandle parent;
    getEnableStateParent(ref, &parent);
    return parent.get().get();
}

float ScriptEffectElapsedSeconds(Global, RE::Actor* target, RE::EffectSetting* effect)
{
    auto* list = target && effect ? target->GetActiveEffectList() : nullptr;
    if (!list) return 0.0F;
    for (const auto& active : list->data) {
        if (active && active->effect && active->effect->effectSetting == effect) return active->elapsedSeconds;
    }
    return 0.0F;
}

// FO4 keeps the merchant container on the vendor faction (FACTION_VENDOR_DATA), saved under
// CHANGE_FACTION_VENDOR_DATA; actors have no ExtraMerchantContainer any more. Bit 14 of FACT DATA is Vendor.
void SetMerchantContainer(Global, RE::Actor* actor, RE::TESObjectREFR* container)
{
    constexpr std::uint32_t kVendorFlag = 1u << 14;
    auto* faction = actor ? actor->vendorFaction : nullptr;
    if (const auto* npc = actor && !faction ? actor->GetNPC() : nullptr) {
        for (const auto& entry : npc->factions) {
            if (entry.faction && (entry.faction->data.flags & kVendorFlag)) {
                faction = entry.faction;
                break;
            }
        }
    }
    if (!faction) {
        spdlog::warn("Fusion:Geck: SetMerchantContainer on {:08X}: no vendor faction", actor ? actor->GetFormID() : 0);
        return;
    }
    faction->vendorData.merchantContainer = container;
    faction->AddChange(RE::CHANGE_TYPES::kFactionVendorData);
}

// FO4 picks sleep or wait itself (sleep only from a bed), so the GECK sleep argument is not passed on.
void ShowSleepWaitMenu(Global)
{
    if (auto* queue = RE::UIMessageQueue::GetSingleton()) queue->AddMessage("SleepWaitMenu", RE::UI_MESSAGE_TYPE::kShow);
}

// ---- Tag skills (provided by the skill mod) -----------------------------------------------------------------------

bool (*tagSkillIsTagged)(const RE::ActorValueInfo*){};
void (*tagSkillSetTagged)(const RE::ActorValueInfo*, bool){};

bool IsPlayerTagSkill(Global, RE::ActorValueInfo* skill)
{
    return tagSkillIsTagged && tagSkillIsTagged(skill);
}

void SetPlayerTagSkill(Global, RE::ActorValueInfo* skill, bool tagged)
{
    if (tagSkillSetTagged) tagSkillSetTagged(skill, tagged);
    else spdlog::warn("Fusion:Geck: SetPlayerTagSkill without a skill mod; nothing tagged");
}

// ---- Player controls -----------------------------------------------------------------------------------------------

constexpr std::uint32_t Bit(UserFlag flag) { return static_cast<std::uint32_t>(flag); }

constexpr std::uint32_t kManagedUserEvents = Bit(UserFlag::kMovement) | Bit(UserFlag::kMainFour) |
    Bit(UserFlag::kFighting) | Bit(UserFlag::kPOVSwitch) | Bit(UserFlag::kLooking) | Bit(UserFlag::kActivate) |
    Bit(UserFlag::kSneaking);

struct Controls
{
    std::uint32_t disabledUserEvents{};
    std::uint32_t fastTravelDisabled{};
};

// GECK controls are global, so one plugin-owned layer carries them, like the engine's
// "Console/old script system" layer in Script::DisablePlayerControlsFunction.
Controls controls;
pure::ControlWriters controlWriters;
RE::BSTSmartPointer<RE::BSInputEnableLayer> layer;

std::uint32_t UserEvents(bool movement, bool pipboy, bool fighting, bool pov, bool looking, bool rollover, bool sneaking)
{
    std::uint32_t flags{};
    if (movement) flags |= Bit(UserFlag::kMovement);
    // Not kMenu: that also takes the X and Y buttons from every menu (SPECIAL's Accept, a movie's skip).
    if (pipboy) flags |= Bit(UserFlag::kMainFour);
    if (fighting) flags |= Bit(UserFlag::kFighting);
    if (pov) flags |= Bit(UserFlag::kPOVSwitch);
    if (looking) flags |= Bit(UserFlag::kLooking);
    if (rollover) flags |= Bit(UserFlag::kActivate);
    if (sneaking) flags |= Bit(UserFlag::kSneaking);
    return flags;
}

void ApplyControls()
{
    auto* manager = RE::BSInputEnableManager::GetSingleton();
    if (!manager) return;
    if (!layer && (!manager->AllocateNewLayer(layer, "Fusion:Geck") || !layer)) {
        spdlog::error("Fusion:Geck: no input enable layer; player controls unchanged");
        return;
    }
    const auto id = layer->layerID;
    const auto enabled = kManagedUserEvents & ~controls.disabledUserEvents;
    if (enabled) manager->EnableUserEvent(id, static_cast<UserFlag>(enabled), true, kSender);
    if (controls.disabledUserEvents) manager->EnableUserEvent(id, static_cast<UserFlag>(controls.disabledUserEvents), false, kSender);
    manager->EnableOtherEvent(id, OtherFlag::kFastTravel, controls.fastTravelDisabled == 0, kSender);
}

void DisablePlayerControls(RE::BSScript::IVirtualMachine&, std::uint32_t stack, Global, bool movement, bool pipboy, bool fighting,
    bool pov, bool looking, bool rollover, bool sneaking)
{
    controls.disabledUserEvents |= controlWriters.Claim(stack, UserEvents(movement, pipboy, fighting, pov, looking, rollover, sneaking));
    ApplyControls();
}

void EnablePlayerControls(RE::BSScript::IVirtualMachine&, std::uint32_t stack, Global, bool movement, bool pipboy, bool fighting,
    bool pov, bool looking, bool rollover, bool sneaking)
{
    controls.disabledUserEvents &= ~controlWriters.Claim(stack, UserEvents(movement, pipboy, fighting, pov, looking, rollover, sneaking));
    ApplyControls();
}

void EnableFastTravel(Global, bool enable)
{
    controls.fastTravelDisabled = enable ? 0 : 1;
    ApplyControls();
}

// ---- Packages, conversation, animation ----------------------------------------------------------------------------

RE::TESPackage* CurrentPackage(RE::Actor* actor)
{
    using GetCurrentPackageFn = RE::TESPackage* (*)(RE::Actor*);
    static REL::Relocation<GetCurrentPackageFn> getCurrentPackage{ ids::ActorGetCurrentPackage };
    return getCurrentPackage(actor);
}

// Not Actor::GetPackage: it reports a change to the running package as it picks.
RE::TESPackage* PackageDue(RE::Actor* actor)
{
    if (auto* package = actor->CheckForCurrentAliasPackage()) return package;
    using QualifyAsCurrentPackageFn = bool (*)(RE::TESPackage*, RE::Actor*);
    static REL::Relocation<QualifyAsCurrentPackageFn> qualifies{ ids::TESPackageQualifyAsCurrentPackage };
    auto* base = actor->GetObjectReference();
    auto* npc = base ? base->As<RE::TESNPC>() : nullptr;
    if (!npc) return nullptr;
    for (auto* package : npc->aiPackList.listPackages) {
        if (package && qualifies(package, actor)) return package;
    }
    return nullptr;
}

// Script packages that have not ended yet, by actor.
// shortcut: not saved, so an evaluation after a load in the middle of one still ends it.
std::mutex scriptPackagesLock;
std::unordered_map<RE::TESFormID, RE::TESFormID> scriptPackages;
// Packages that ended while their actor has not left them yet: a greeting is still said then.
std::unordered_map<RE::TESFormID, RE::TESFormID> endedPackages;
// Packages that got "must complete" from AddScriptPackageNow. Schedules can use them too, so it goes with the last actor.
std::unordered_set<RE::TESFormID> heldPackages;

void ReleasePackage(RE::TESFormID id)
{
    if (std::ranges::any_of(scriptPackages, [id](const auto& entry) { return entry.second == id; }) || heldPackages.erase(id) == 0) return;
    if (auto* package = RE::TESForm::GetFormByID<RE::TESPackage>(id)) package->data.packFlags &= ~kMustCompleteFlag;
}

bool RunsScriptPackage(const RE::Actor* actor, const RE::TESPackage* running)
{
    const std::scoped_lock guard(scriptPackagesLock);
    const auto found = scriptPackages.find(actor->GetFormID());
    return found != scriptPackages.end() && found->second == running->GetFormID();
}

void ScriptPackageOver(RE::TESFormID actor, RE::TESFormID package)
{
    const std::scoped_lock guard(scriptPackagesLock);
    if (const auto found = scriptPackages.find(actor); found != scriptPackages.end() && found->second == package) {
        scriptPackages.erase(found);
        ReleasePackage(package);
    }
}

void NotePackageEvent(RE::TESFormID actor, RE::TESFormID package, bool ended)
{
    const std::scoped_lock guard(scriptPackagesLock);
    if (ended) endedPackages[actor] = package;
    else endedPackages.erase(actor);
}

bool YetToLeave(RE::TESFormID actor, RE::TESFormID package)
{
    const std::scoped_lock guard(scriptPackagesLock);
    const auto found = endedPackages.find(actor);
    return found != endedPackages.end() && found->second == package;
}

void EvaluatePackageNow(RE::Actor* actor)
{
    const auto* running = CurrentPackage(actor);
    // Actor::EvaluatePackage ends the running action first, and a script package without one counts as completed.
    if (running && RunsScriptPackage(actor, running)) {
        spdlog::info("Fusion:Geck: {:08X} keeps script package {:08X}; not evaluated", actor->GetFormID(), running->GetFormID());
        return;
    }
    // The actor can pick the package a stage unlocks before the stage's script asks for it.
    if (running && pure::SpentByEvaluation(running->data.packFlags, running->packSched.psData.duration) && PackageDue(actor) == running) {
        spdlog::info("Fusion:Geck: {:08X} already runs package {:08X}; not evaluated again", actor->GetFormID(), running->GetFormID());
        return;
    }
    using EvaluatePackageFn = void (*)(RE::Actor*, bool, bool);
    static REL::Relocation<EvaluatePackageFn> evaluate{ ids::ActorEvaluatePackage };
    evaluate(actor, false, false);
}

// FNV keeps a script package until it completes. AIProcess::CheckforNewPackage keeps only one that must complete, and
// goes back to the schedule at once with any other: New Vegas' lift robot never came to ask "Where to?".
// PutCreatedPackage then runs it now, as Actor::InitiateSummonCreatureDefendPackage does.
// shortcut: a game loaded while such a package runs goes back to the schedule, as neither flag is saved.
void AddScriptPackageNow(RE::Actor* actor, RE::TESPackage* package)
{
    package->data.packFlags |= kScriptPackageFlag;
    {
        const std::scoped_lock guard(scriptPackagesLock);
        const auto before = std::exchange(scriptPackages[actor->GetFormID()], package->GetFormID());
        if (before != package->GetFormID()) ReleasePackage(before);
        if ((package->data.packFlags & kMustCompleteFlag) == 0) {
            package->data.packFlags |= kMustCompleteFlag;
            heldPackages.insert(package->GetFormID());
        }
    }
    actor->PutCreatedPackage(package, false, false, false);
    // What the last package left behind would complete this one before it began: its "procedure done" bit, which
    // AIProcess::CheckforNewPackage clears for its own picks, and an evaluation asked for but not made yet.
    constexpr std::uint8_t kProcedureDone = 0x2;
    constexpr std::uint32_t kEvaluationAsked = 0x10000;
    actor->currentProcess->lowProcessFlags &= static_cast<std::uint8_t>(~kProcedureDone);
    actor->niFlags.flags &= ~kEvaluationAsked;
}

// Actor::CleanupCommandedActor drops a script package the same way: clear TESPackage::SetScriptPackage on the
// running package, then the next evaluation picks the schedule.
void RemoveScriptPackageNow(RE::Actor* actor, RE::TESPackage* package)
{
    auto* running = CurrentPackage(actor);
    if (!running || (running->data.packFlags & kScriptPackageFlag) == 0 || (package && running != package)) return;
    running->data.packFlags &= ~kScriptPackageFlag;
    ScriptPackageOver(actor->GetFormID(), running->GetFormID());
    EvaluatePackageNow(actor);
}

// A GECK script runs to its end before any actor changes package. Papyrus runs the new package's fragment beside the
// script that asked for it, which then overwrites what the fragment set. So the change waits for the script's stack.
// shortcut: not for the stack that called it (SetStage), and a save in between loses the order.
std::mutex ordersLock;
std::vector<pure::PackageOrder> orders;

void OrderPackage(pure::PackageOrder::Kind kind, std::uint32_t stack, RE::Actor* actor, RE::TESPackage* package)
{
    if (!actor || !actor->currentProcess) return;
    const std::scoped_lock guard(ordersLock);
    orders.push_back({ kind, stack, actor->GetFormID(), package ? package->GetFormID() : 0 });
}

void EvaluatePackage(RE::BSScript::IVirtualMachine&, std::uint32_t stack, Global, RE::Actor* actor)
{
    OrderPackage(pure::PackageOrder::Kind::kEvaluate, stack, actor, nullptr);
}

void AddScriptPackage(RE::BSScript::IVirtualMachine&, std::uint32_t stack, Global, RE::Actor* actor, RE::TESPackage* package)
{
    if (package) OrderPackage(pure::PackageOrder::Kind::kAdd, stack, actor, package);
}

void RemoveScriptPackage(RE::BSScript::IVirtualMachine&, std::uint32_t stack, Global, RE::Actor* actor, RE::TESPackage* package)
{
    OrderPackage(pure::PackageOrder::Kind::kRemove, stack, actor, package);
}

bool HasOrders()
{
    const std::scoped_lock guard(ordersLock);
    return !orders.empty();
}

void TickOrders()
{
    if (const auto* ui = RE::UI::GetSingleton(); !ui || ui->GameIsPaused()) return;
    const auto* game = RE::GameVM::GetSingleton();
    auto* vm = game ? static_cast<RE::BSScript::Internal::VirtualMachine*>(game->GetVM().get()) : nullptr;
    if (!vm) return;
    std::vector<pure::PackageOrder> due;
    {
        const std::scoped_lock guard(ordersLock);
        due = pure::TakeDueOrders(orders, [vm](std::uint32_t stack) {
            RE::BSAutoLock lock{ vm->runningStacksLock };
            return vm->allRunningStacks.find(stack) != vm->allRunningStacks.end();
        });
    }
    for (const auto& order : due) {
        auto* actor = RE::TESForm::GetFormByID<RE::Actor>(order.actor);
        if (!actor || !actor->currentProcess || actor->IsDeleted() || actor->IsDisabled()) continue;
        auto* package = order.package ? RE::TESForm::GetFormByID<RE::TESPackage>(order.package) : nullptr;
        if (order.package && !package) continue;
        switch (order.kind) {
        case pure::PackageOrder::Kind::kEvaluate:
            EvaluatePackageNow(actor);
            break;
        case pure::PackageOrder::Kind::kAdd:
            // Leaving the last run of the package would end the new one with it.
            if (order.ticks <= pure::PackageOrder::kWaitLimit && YetToLeave(order.actor, order.package) && PackageDue(actor) != package) {
                EvaluatePackageNow(actor);
                const std::scoped_lock guard(ordersLock);
                orders.push_back(order);
                break;
            }
            AddScriptPackageNow(actor, package);
            break;
        case pure::PackageOrder::Kind::kRemove:
            RemoveScriptPackageNow(actor, package);
            break;
        }
    }
}

// Who each actor last said a conversation line to (StartConversation, SayReply), so the reply to it knows its partner.
// Main thread only, not saved: a conversation lasts seconds.
std::unordered_map<RE::TESFormID, RE::TESFormID> conversationPartners;
// Reply INFOs whose result script ran without the line being said. Their own SayReply stops there: converted
// conversation topics loop (A's reply leads back to A), and nobody is there to say them.
std::unordered_set<RE::TESFormID> unsaidReplies;
// The topic each non-actor (an intercom) last said. The end fragment of its line names the actor it speaks for, or None.
std::unordered_map<RE::TESFormID, RE::TESFormID> objectLines;
// Non-actors with a line playing. The engine runs an object's line on to its end only in a scene or in the player's
// dialogue menu: after a plain Say its subtitle stays and its end fragment never runs, so the conversation stops there.
std::unordered_set<RE::TESFormID> speakingObjects;

// Papyrus ObjectReference.Say(topic, speakAs, false, target).
void SayTopic(RE::TESObjectREFR* speaker, RE::TESTopic* topic, RE::TESObjectREFR* target, RE::Actor* speakAs = nullptr)
{
    using SayTopicFn = void (*)(RE::TESObjectREFR*, RE::TESTopic*, RE::TESTopicInfo*, RE::Actor*, RE::TESObjectREFR*, bool);
    static REL::Relocation<SayTopicFn> sayTopic{ ids::GameScriptSayTopic };
    sayTopic(speaker, topic, nullptr, speakAs, target, false);
}

RE::TESTopicInfo* MatchingInfo(RE::TESTopic* topic, RE::TESObjectREFR* speaker, RE::TESObjectREFR* target)
{
    using GetMatchingInfoFn = RE::TESTopicInfo* (*)(RE::TESTopic*, RE::TESObjectREFR*, RE::TESObjectREFR*);
    static REL::Relocation<GetMatchingInfoFn> getMatchingInfo{ ids::TESTopicGetMatchingInfo };
    return getMatchingInfo(topic, speaker, target);
}

RE::BGSTalkingActivator* TalkingActivator(RE::TESObjectREFR* ref)
{
    auto* base = ref ? ref->GetObjectReference() : nullptr;
    return base && base->GetFormType() == RE::ENUM_FORM_ID::kTACT ? static_cast<RE::BGSTalkingActivator*>(base) : nullptr;
}

// The actor a talking activator speaks for (SetTalkingActivatorActor).
RE::Actor* VoiceOf(RE::TESObjectREFR* ref)
{
    auto* activator = TalkingActivator(ref);
    return activator && activator->tempRef ? activator->tempRef->As<RE::Actor>() : nullptr;
}

struct Line
{
    RE::TESObjectREFR* speaker;
    RE::TESObjectREFR* listener;
    RE::TESTopicInfo* info;
};

// The topic's line from one conversation party to the other, and who its conditions judged: GetIsID names either the
// actor a talking activator speaks for or the activator.
Line FindLine(RE::TESTopic* topic, RE::TESObjectREFR* speaker, RE::TESObjectREFR* listener)
{
    const auto judged = [](RE::TESObjectREFR* ref) {
        // Conditions read an actor's AIProcess unchecked (see Condition).
        const auto safe = [](RE::TESObjectREFR* party) {
            auto* actor = party ? party->As<RE::Actor>() : nullptr;
            return actor && !actor->currentProcess ? nullptr : party;
        };
        auto* voice = safe(VoiceOf(ref));
        return std::array{ voice ? voice : safe(ref), safe(ref) };
    };
    const auto listeners = judged(listener);
    for (auto* from : judged(speaker)) {
        if (!from) continue;
        for (auto* to : listeners) {
            if (auto* info = MatchingInfo(topic, from, to)) return { from, to, info };
        }
    }
    return { speaker, listeners[1], nullptr };
}

void RunInfoResult(RE::TESTopicInfo* info, bool end, RE::TESObjectREFR* speaker)
{
    // The engine takes BSPointerHandle by address (user copy ctor); by value it lands in r8 as a raw integer.
    using RunResultFn = RE::BGSScene* (*)(RE::TESTopicInfo*, std::uint32_t, const RE::ObjectRefHandle&, bool);
    static REL::Relocation<RunResultFn> runResult{ ids::TESTopicInfoRunResult };
    runResult(info, end ? 1 : 0, speaker->GetHandle(), false);
}

// GameScript::SayTopic (Papyrus Say) judges a high-process speaker's INFO conditions against its dialogue item target
// and ignores its target argument, so the target goes there first, as BGSProcedureSay::Process does.
void SayTo(RE::Actor* speaker, RE::TESTopic* topic, RE::Actor* target)
{
    speaker->dialogueItemTarget = target ? target->GetHandle() : RE::ObjectRefHandle{};
    if (target) conversationPartners[speaker->GetFormID()] = target->GetFormID();
    SayTopic(speaker, topic, target);
}

void SayNow(RE::Actor* speaker, RE::TESTopic* topic, RE::TESObjectREFR* listener)
{
    auto* actor = listener ? listener->As<RE::Actor>() : nullptr;
    if (!listener) {
        SayTopic(speaker, topic, nullptr);
    } else if (actor && actor != RE::PlayerCharacter::GetSingleton()) {
        SayTo(speaker, topic, actor);
    } else {
        // The engine reads the target before SayTopic returns. Left set, it would make the player SayReply's partner, or
        // the actor at the other end of an intercom.
        auto* target = actor ? actor : FindLine(topic, speaker, listener).listener;
        if (!actor) conversationPartners[speaker->GetFormID()] = listener->GetFormID();
        const auto previous = std::exchange(speaker->dialogueItemTarget, target ? target->GetHandle() : RE::ObjectRefHandle{});
        SayTopic(speaker, topic, target);
        speaker->dialogueItemTarget = previous;
    }
}

// A speaker that is no actor holds one line at a time and lets go of it as it ends, so none of Say's waiting applies.
void SayFromObject(RE::TESObjectREFR* speaker, RE::TESTopic* topic, RE::TESObjectREFR* listener)
{
    const auto line = FindLine(topic, speaker, listener);
    objectLines[topic->GetFormID()] = speaker->GetFormID();
    speakingObjects.insert(speaker->GetFormID());
    if (listener) conversationPartners[speaker->GetFormID()] = listener->GetFormID();
    SayTopic(speaker, topic, line.listener, line.speaker->As<RE::Actor>());
}

// Each frame, as a scene's dialogue action does: the line's timer counts the frame's delta.
void FinishObjectLines(RE::PlayerCharacter*, float)
{
    const std::vector speaking(speakingObjects.begin(), speakingObjects.end());
    for (const auto id : speaking) {
        auto* object = RE::TESForm::GetFormByID<RE::TESObjectREFR>(id);
        if (!object || !object->extraList || !object->extraList->HasType(RE::EXTRA_DATA_TYPE::kSayToTopicInfo)) {
            speakingObjects.erase(id);
            continue;
        }
        object->UpdateSoundCallBack(false);
    }
}

// GECK scripts chain lines: the one that ended starts the next (SayToDone). FO4 raises a line's end before it has let
// go of the speaker, and a Say then loses the new line: AIProcess::ProcessGreet_High drops it while the speaker still
// counts as talking, and Actor::StopCurrentDialogue ends the old line again and has the next end callback ignored, so
// the script waits forever. So the next line waits for the speaker, and one that goes quiet unfinished is finished.
std::mutex linesLock;
std::unordered_map<RE::TESFormID, pure::SpokenLine> lines;

// GECK: an actor's dialogue package lasts until its conversation is over. Here it ends as the conversation starts, and a
// line of it may set the stage of the actor's next package, a force greet that would cut in. The engine keeps force
// greets waiting while the player's aiConversationRunning is set. It only tests that pointer, but a save writes it as a
// form: the player is one, and no dialogue package, so loading clears it.
pure::ConversationHold conversation;
RE::TESFormID conversationTopic{};

// GECK: both actors of a conversation stay on the dialogue package that started it until the conversation is over.
// Here that package ends as the conversation starts, so the next one would start early: a once-per-day force greet
// whose line a later line unlocks fails and is spent. So they pick no package while the conversation is held.
std::mutex talkersLock;
std::unordered_set<RE::TESFormID> talkers;
std::atomic_bool anyTalkers{};

void ReleaseTalkers()
{
    const std::scoped_lock guard(talkersLock);
    talkers.clear();
    anyTalkers = false;
}

void HoldForceGreets(RE::TESTopic* topic, bool start, std::initializer_list<RE::TESObjectREFR*> parties)
{
    bool held{};
    {
        const std::scoped_lock guard(linesLock);
        conversationTopic = topic->GetFormID();
        if (start) conversation.Start();
        else conversation.Line();
        held = conversation.left > 0;
    }
    if (!held) return;
    const std::scoped_lock guard(talkersLock);
    for (auto* party : parties) {
        if (party && party->As<RE::Actor>()) talkers.insert(party->GetFormID());
    }
    anyTalkers = !talkers.empty();
}

void ShowConversation(bool running)
{
    auto* player = RE::PlayerCharacter::GetSingleton();
    if (!player) return;
    auto* const ours = reinterpret_cast<RE::DialoguePackage*>(player);
    if (running && !player->aiConversationRunning) {
        player->aiConversationRunning = ours;
        spdlog::info("Fusion:Geck: force greets held for the conversation in topic {:08X}", conversationTopic);
    } else if (!running && player->aiConversationRunning == ours) {
        player->aiConversationRunning = nullptr;
        spdlog::info("Fusion:Geck: force greets released, topic {:08X}'s conversation is over", conversationTopic);
    }
}

struct LineEntry
{
    RE::TESFormID speaker;
    RE::TESFormID topic;
    RE::TESFormID listener;
    RE::TESFormID info;
    pure::SpokenLine::State state;
};

void Say(RE::TESObjectREFR* ref, RE::TESTopic* topic, RE::TESObjectREFR* listener)
{
    auto* speaker = ref->As<RE::Actor>();
    if (!speaker) {
        SayFromObject(ref, topic, listener);
        return;
    }
    if (!speaker->currentProcess || !speaker->Get3D() || speaker->IsDead(false)) {
        SayNow(speaker, topic, listener);
        return;
    }
    bool now{};
    {
        const std::scoped_lock guard(linesLock);
        now = lines[speaker->GetFormID()].Start(topic->GetFormID(), listener ? listener->GetFormID() : 0);
    }
    if (now) SayNow(speaker, topic, listener);
}

// Not IsTalking: a speaker whose end callback was ignored counts as talking for good.
bool VoicePlaying(RE::Actor* speaker)
{
    if (speaker->voiceTimer > 0.0F) return true;
    auto* high = speaker->currentProcess->high;
    return high && (high->soundHandle[0].IsPlaying() || high->soundHandle[1].IsPlaying());
}

bool HasLines()
{
    const std::scoped_lock guard(linesLock);
    return !lines.empty() || conversation.left > 0;
}

void TickLines()
{
    if (const auto* ui = RE::UI::GetSingleton(); !ui || ui->GameIsPaused()) return;
    std::vector<std::pair<RE::TESFormID, pure::SpokenLine>> due;
    bool talking{};
    {
        const std::scoped_lock guard(linesLock);
        talking = conversation.Tick();
        for (auto it = lines.begin(); it != lines.end();) {
            auto* speaker = RE::TESForm::GetFormByID<RE::Actor>(it->first);
            if (!speaker || speaker->IsDeleted() || speaker->IsDisabled() || speaker->IsDead(false)) {
                it = lines.erase(it);
                continue;
            }
            // A save's speakers load after its lines.
            if (!speaker->currentProcess || !speaker->Get3D()) {
                it = ++it->second.absent > pure::SpokenLine::kAbsentLimit ? lines.erase(it) : std::next(it);
                continue;
            }
            it->second.absent = 0;
            switch (it->second.Tick(speaker->IsTalking(), VoicePlaying(speaker))) {
            case pure::SpokenLine::Act::kForget:
                it = lines.erase(it);
                continue;
            case pure::SpokenLine::Act::kSay:
            case pure::SpokenLine::Act::kFinish:
                due.emplace_back(*it);
                break;
            case pure::SpokenLine::Act::kNone:
                break;
            }
            ++it;
        }
    }
    ShowConversation(talking);
    if (!talking) ReleaseTalkers();
    // Outside the lock: both raise the topic info events the sink below locks for.
    for (const auto& [id, line] : due) {
        auto* speaker = RE::TESForm::GetFormByID<RE::Actor>(id);
        if (!speaker) continue;
        if (line.info) {
            auto* info = RE::TESForm::GetFormByID<RE::TESTopicInfo>(line.info);
            if (!info) continue;
            spdlog::info("Fusion:Geck: {:08X}'s line {:08X} ended unreported; its end runs now", id, line.info);
            RunInfoResult(info, true, speaker);
            continue;
        }
        auto* topic = RE::TESForm::GetFormByID<RE::TESTopic>(line.topic);
        auto* listener = line.listener ? RE::TESForm::GetFormByID<RE::TESObjectREFR>(line.listener) : nullptr;
        if (!topic) continue;
        if (line.retries) {
            if (!FindLine(topic, speaker, listener).info) continue;
            spdlog::info("Fusion:Geck: {:08X} never started topic {:08X}; said again", id, line.topic);
        }
        SayNow(speaker, topic, listener);
    }
}

// Taken, so a finished conversation does not answer the speaker's later lines; else the engine's dialogue target.
RE::TESObjectREFR* TakeConversationPartner(RE::TESObjectREFR* speaker)
{
    if (const auto recorded = conversationPartners.extract(speaker->GetFormID())) {
        if (auto* ref = RE::TESForm::GetFormByID<RE::TESObjectREFR>(recorded.mapped())) return ref;
    }
    auto* actor = speaker->As<RE::Actor>();
    const auto target = actor ? actor->dialogueItemTarget.get() : nullptr;
    return target ? target->As<RE::Actor>() : nullptr;
}

// GECK runs `Begin SayToDone <topic>` also when none of the topic's lines may be said; New Vegas' ending asks for every
// slide in turn and leaves the untold ones to that. The converter runs the block from the end of each line, so here it
// runs from the script. False when the speaker's scripts have no such block.
bool RunSayToDone(RE::TESObjectREFR* speaker, RE::TESTopic* topic)
{
    // shortcut: a silent topic asked for again at once stays silent, a script that waits for a line that way would need a timer
    static std::unordered_map<std::uint64_t, std::chrono::steady_clock::time_point> last;
    const auto now = std::chrono::steady_clock::now();
    auto& before = last[static_cast<std::uint64_t>(speaker->GetFormID()) << 32 | topic->GetFormID()];
    if (now - std::exchange(before, now) < std::chrono::seconds{ 1 }) return false;
    const auto name = edid::Name(topic);
    const auto* game = RE::GameVM::GetSingleton();
    const auto vm = game ? game->GetVM() : nullptr;
    if (!vm || name.empty()) return false;
    const auto block = "B21_SayToDone_" + name;
    const auto handle = vm->GetObjectHandlePolicy().GetHandleForObject(static_cast<std::uint32_t>(speaker->GetFormType()), speaker);
    std::vector<RE::BSFixedString> scripts;
    vm->ForEachBoundObject(handle, [&](RE::BSScript::Object* script) {
        const auto* type = script ? script->GetTypeInfo() : nullptr;
        for (std::uint32_t i = 0; type && i < type->GetNumMemberFuncs(); ++i) {
            const auto& function = type->GetMemberFuncIter()[i].func;
            if (function && _stricmp(function->GetName().c_str(), block.c_str()) == 0) scripts.emplace_back(type->GetName());
        }
        return RE::BSContainer::ForEachResult::kContinue;
    });
    const RE::BSTThreadScrapFunction<bool(RE::BSScrapArray<RE::BSScript::Variable>&)> noArguments{ [](auto&) { return true; } };
    for (const auto& script : scripts) vm->DispatchMethodCall(handle, script, block.c_str(), noArguments, RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>{});
    return !scripts.empty();
}

// GECK SayTo. An actor that talks to a talking activator starts a conversation with it, as StartConversation does with
// another actor; any other target that is no actor is nobody to talk to.
void SayToActor(Global, RE::TESObjectREFR* speaker, RE::TESTopic* topic, RE::TESObjectREFR* target)
{
    if (!speaker || !topic) return;
    spdlog::info("Fusion:Geck: SayToActor {:08X} says topic {:08X} to {:08X}", speaker->GetFormID(), topic->GetFormID(),
        target ? target->GetFormID() : 0);
    if (speaker->As<RE::Actor>() && target && !target->As<RE::Actor>()) {
        if (TalkingActivator(target)) HoldForceGreets(topic, true, { speaker });
        else target = nullptr;
    }
    if (!FindLine(topic, speaker, target).info && RunSayToDone(speaker, topic)) {
        spdlog::info("Fusion:Geck: {:08X} has nothing to say in topic {:08X}; its SayToDone runs", speaker->GetFormID(), topic->GetFormID());
        return;
    }
    Say(speaker, topic, target);
}

// A script's StartConversation with the player opens the talk by activation once the player can talk (no menu, combat,
// sneaking or other conversation, the speaker close by). The converter gives the speaker's talk quest greetings of
// the GECK topic's lines, first, gated on global B21_Conv_<topic EditorID>: 1 until the talk opens, so FO4 picks one
// of those, and a talk the player starts meanwhile opens on it as well.
std::mutex talksLock;
std::unordered_map<RE::TESFormID, pure::OwedTalk> talks;

bool PlayerTalking()
{
    const auto* topics = RE::MenuTopicManager::GetSingleton();
    return topics && topics->menuOpen;
}

struct TalkEntry
{
    RE::TESFormID speaker;
    RE::TESFormID gate;
};
constexpr float kTalkDistance = 512.0f;

RE::TESFormID ConversationGate(const RE::TESTopic* topic)
{
    const auto name = topic ? edid::Name(topic) : std::string{};
    auto* gate = name.empty() ? nullptr : edid::Find("B21_Conv_" + name);
    return gate && gate->As<RE::TESGlobal>() ? gate->GetFormID() : 0;
}

void SetGate(RE::TESFormID gate, bool owed)
{
    if (auto* global = gate ? RE::TESForm::GetFormByID<RE::TESGlobal>(gate) : nullptr) global->value = owed ? 1.0F : 0.0F;
}

bool CanTalkNow(RE::Actor* speaker)
{
    auto* player = RE::PlayerCharacter::GetSingleton();
    const auto* ui = RE::UI::GetSingleton();
    const auto* main = RE::Main::GetSingleton();
    return player && ui && main && !ui->GameIsPaused() && !main->inMenuMode && !PlayerTalking() && !player->IsInCombat() &&
           !player->IsSneaking() && !speaker->IsInCombat() && !speaker->IsDisabled() && speaker->Get3D() &&
           speaker->GetPosition().GetDistance(player->GetPosition()) <= kTalkDistance;
}

// The source games turn the view to whoever starts a talk. FO4 offers the answers of a scene only to a player who looks
// at the speaker, so Doc Mitchell seemed to fall silent to a player who sat down facing the couch.
void LookAtSpeaker(RE::PlayerCharacter* player, const RE::Actor* speaker)
{
    const auto to = speaker->GetLookingAtLocation() - player->GetLookingAtLocation();
    player->SetAngleOnReference({ -std::atan2(to.z, std::hypot(to.x, to.y)), player->data.angle.y, std::atan2(to.x, to.y) });
}

bool HasTalks()
{
    const std::scoped_lock guard(talksLock);
    return !talks.empty();
}

void TickTalks()
{
    std::vector<RE::Actor*> activate;
    {
        const std::scoped_lock guard(talksLock);
        const auto* topics = RE::MenuTopicManager::GetSingleton();
        for (auto it = talks.begin(); it != talks.end();) {
            auto* speaker = RE::TESForm::GetFormByID<RE::Actor>(it->first);
            const bool opened = speaker && (it->second.Opened(topics && topics->menuOpen && topics->speaker.get().get() == speaker) ||
                                               it->second.Over(VoicePlaying(speaker)));
            if (!speaker || speaker->IsDeleted() || speaker->IsDead(false) || opened) {
                if (opened) spdlog::info("Fusion:Geck: {:08X}'s conversation with the player has opened", it->first);
                SetGate(it->second.gate, false);
                it = talks.erase(it);
                continue;
            }
            if (it->second.Tick(CanTalkNow(speaker))) activate.push_back(speaker);
            ++it;
        }
    }
    auto* player = RE::PlayerCharacter::GetSingleton();
    for (auto* speaker : activate) {
        spdlog::info("Fusion:Geck: {:08X} opens its conversation with the player", speaker->GetFormID());
        LookAtSpeaker(player, speaker);
        speaker->ActivateRef(player, nullptr, 1, true, false, false);
    }
}

bool IsGreeting(const RE::TESTopicInfo* info, RE::TESFormID gate)
{
    constexpr std::uint16_t kGreetingSubtype = 118;
    constexpr std::uint16_t kGetGlobalValue = 74;
    if (!gate) return info->parentTopic->data.subtype == kGreetingSubtype;
    const auto* global = RE::TESForm::GetFormByID(gate);
    for (const auto* item = info->objConditions.head; item; item = item->next) {
        const auto& function = item->data.functionData;
        if (function.function.underlying() == kGetGlobalValue && function.param[0] == global) return true;
    }
    return false;
}

// The line a StartConversation with the player asked for has started: a greeting gated on that talk's global, or any
// greeting where the talk has none.
void TalkBegan(RE::TESFormID speaker, const RE::TESTopicInfo* info)
{
    const std::scoped_lock guard(talksLock);
    const auto found = talks.find(speaker);
    if (found == talks.end() || found->second.said || found->second.made == 0 || !IsGreeting(info, found->second.gate)) return;
    found->second.said = true;
    spdlog::info("Fusion:Geck: {:08X} says its line of the conversation with the player", speaker);
}

// Script::StartConversation without its location arguments. Between two NPCs the GECK topic is the conversation's
// first line, which no FO4 dialogue package plays: the speaker says it to the target, and SayReply carries the
// conversation on. With the player, see TickTalks.
void StartConversation(Global, RE::TESObjectREFR* speakerRef, RE::Actor* target, RE::TESTopic* topic)
{
    auto* player = RE::PlayerCharacter::GetSingleton();
    auto* speaker = speakerRef ? speakerRef->As<RE::Actor>() : nullptr;
    // An intercom or a control panel talks once activated. Its own script may block that, so only the default runs.
    if (!speaker && target && target == player && TalkingActivator(speakerRef)) {
        speakerRef->ActivateRef(player, nullptr, 1, true, false, false);
        return;
    }
    if (!speaker || !target || speaker->IsDeleted() || target->IsDeleted()) return;
    if (speaker->DoGetSitSleepState() == RE::SIT_SLEEP_STATE::kIsSleeping) return;
    if (speaker == player) {
        target->ActivateRef(player, nullptr, 1, false, false, false);
        return;
    }
    if (topic && target != player) {
        // An unloaded conversation is nowhere near a force greet the player could miss.
        if (speaker->Get3D()) HoldForceGreets(topic, true, { speaker, target });
        Say(speaker, topic, target);
        return;
    }
    // Converted greetings need player activation, which InitiateDialogue's dialogue package never gives; a dead speaker
    // would open a container. Scripts repeat the call until the talk has begun: the same talk is owed once.
    if (target == player) {
        if (speaker->IsDead(false)) return;
        const auto gate = ConversationGate(topic);
        bool fresh{};
        {
            const std::scoped_lock guard(talksLock);
            auto [it, inserted] = talks.try_emplace(speaker->GetFormID(), pure::OwedTalk{ .gate = gate });
            fresh = inserted || it->second.gate != gate;
            if (it->second.gate != gate) {
                SetGate(it->second.gate, false);
                it->second = { .gate = gate };
            }
            SetGate(gate, true);
        }
        if (fresh) {
            spdlog::info("Fusion:Geck: StartConversation {:08X} -> player, topic {:08X}{}", speaker->GetFormID(), topic ? topic->GetFormID() : 0,
                topic && !gate ? " (no B21_Conv_ gate: the talk opens on a greeting)" : "");
            TickTalks();
        }
        // A distant speaker comes over (FNV walks up to talk too), and the talk opens when it is close.
        if (speaker->Get3D() && speaker->GetPosition().GetDistance(player->GetPosition()) <= kTalkDistance) return;
    }
    speaker->InitiateDialogue(target, nullptr, nullptr);
    constexpr std::int8_t kDialoguePackage = 28;
    if (auto* package = CurrentPackage(speaker); package && package->data.packType == kDialoguePackage) {
        player->aiConversationRunning = reinterpret_cast<RE::DialoguePackage*>(package);
        spdlog::info("Fusion:Geck: StartConversation {:08X} -> {:08X}: InitiateDialogue, force greets held by its dialogue package",
            speaker->GetFormID(), target->GetFormID());
    }
}

// GECK conversation choices (INFO TCLT, which FO4 INFOs lack): the fragment of a line that had them calls this when the
// line ends. The partner says the reply topic back (abKeepSpeaker: FNV next speaker Self, the speaker goes on), or the
// other one when it has no line there (FNV's Either). A reply nobody can voice still runs its result script, so quests
// move on: the matched INFO's when its actor is there but dead or disabled, else akFallback (the porting tool's pick).
void SayReply(Global, RE::TESTopicInfo* said, RE::Actor* speakingActor, RE::TESTopicInfo* reply, bool keepSpeaker, RE::TESTopicInfo* fallback)
{
    auto* topic = reply ? reply->parentTopic : nullptr;
    RE::TESObjectREFR* const player = RE::PlayerCharacter::GetSingleton();
    const auto id = [](const RE::TESForm* form) { return form ? form->GetFormID() : 0; };
    if (!said || !topic) {
        spdlog::info("Fusion:Geck: SayReply stops: said {:08X}, reply {:08X}, reply topic {:08X}", id(said), id(reply), id(topic));
        return;
    }
    if (unsaidReplies.erase(said->GetFormID())) {
        spdlog::info("Fusion:Geck: SayReply {:08X} stops: its result script already ran unsaid", id(said));
        return;
    }
    RE::TESObjectREFR* speaker = speakingActor;
    if (const auto line = objectLines.find(said->parentTopic ? said->parentTopic->GetFormID() : 0); line != objectLines.end()) {
        auto* object = RE::TESForm::GetFormByID<RE::TESObjectREFR>(line->second);
        if (object && (!speakingActor || speakingActor == VoiceOf(object))) {
            speaker = object;
            objectLines.erase(line);
        }
    }
    if (!speaker || speaker == player) {
        spdlog::info("Fusion:Geck: SayReply {:08X} stops: speaker {:08X} (speaking actor {:08X})", id(said), id(speaker), id(speakingActor));
        return;
    }
    auto* partner = TakeConversationPartner(speaker);
    const std::array order{ keepSpeaker ? speaker : partner, keepSpeaker ? partner : speaker };
    // The player never says a conversation line: FNV ends the conversation there.
    if (order[0] == player) {
        spdlog::info("Fusion:Geck: SayReply {:08X} ends: the player's turn", id(said));
        return;
    }
    RE::TESObjectREFR* silent = nullptr;
    RE::TESTopicInfo* line = nullptr;
    for (std::size_t i = 0; i < order.size(); ++i) {
        auto* replier = order[i];
        if (!replier || replier == player || replier->IsDeleted()) continue;
        const auto found = FindLine(topic, replier, order[1 - i]);
        auto* match = found.info;
        if (!match) continue;
        // An unloaded speaker's line ends at once, so a conversation that loops (a monologue whose lines lead back to its
        // own topic) would run at script speed for good: it ends here, as FO3/FNV say nothing out of the loaded area.
        if (!replier->IsDead(false) && !replier->IsDisabled() && replier->Get3D()) {
            spdlog::info("Fusion:Geck: SayReply {:08X}: {:08X} says {:08X} (topic {:08X}) to {:08X}", id(said), id(replier), id(match),
                id(topic), id(found.listener ? order[1 - i] : nullptr));
            HoldForceGreets(topic, false, { replier, order[1 - i] });
            Say(replier, topic, found.listener ? order[1 - i] : nullptr);
            return;
        }
        if (!line) {
            silent = replier;
            line = match;
        }
    }
    auto* run = line ? line : fallback;
    spdlog::info("Fusion:Geck: SayReply {:08X}: nobody voices topic {:08X} (speaker {:08X}, partner {:08X}); result of {:08X} runs unsaid",
        id(said), id(topic), id(speaker), id(partner), id(run));
    if (!run) return;
    unsaidReplies.insert(run->GetFormID());
    auto* ref = silent ? silent : order[0] ? order[0] : speaker;
    RunInfoResult(run, false, ref);
    RunInfoResult(run, true, ref);
}

// Script::IsAnimPlayingFunction: the reference's NiControllerManager, a named sequence or ("") any one.
bool IsAnimPlaying(Global, RE::TESObjectREFR* ref, RE::BSFixedString group)
{
    auto* root = ref ? ref->Get3D() : nullptr;
    auto* manager = root ? RE::NiControllerManager::GetNiControllerManager(root->IsNode()) : nullptr;
    if (!manager) return false;
    const auto playing = [](const RE::NiControllerSequence* sequence) {
        return sequence && sequence->state != RE::NiControllerSequence::AnimState::kInactive;
    };
    if (!group.empty()) return playing(manager->GetSequenceByName(group));
    for (std::uint16_t index = 0; index < manager->GetSequenceCount(); ++index) {
        if (playing(manager->GetSequenceAt(index))) return true;
    }
    return false;
}

// Script::GetTalkedToPCConditionFunction reads form flag 0x40 on the actor.
bool GetTalkedToPC(Global, RE::Actor* actor)
{
    return actor && (actor->formFlags & 0x40) != 0;
}

// Script::SetTalkingActivatorActorFunction is BGSTalkingActivator::SetTempRef(actor) on the reference's base, which
// stores the actor and marks change flag 0x800000 so it saves.
void SetTalkingActivatorActor(Global, RE::TESObjectREFR* activator, RE::Actor* actor)
{
    auto* tact = TalkingActivator(activator);
    if (!tact) return;
    tact->tempRef = actor;
    if (actor) tact->AddChange(0x800000);
    else tact->RemoveChange(0x800000);
}

// FO4 keeps the GECK command (Script::UseWeaponFunction), but its package has no procedure tree and nothing runs its type
// any more: the actor stands in it for good. So the package is a created one like Actor::InitiateKeepAnEyeOnPackage's,
// with the tree of FO4's own UseWeapon template (go there, then fire).
constexpr RE::TESFormID kUseWeaponTemplate = 0x01D6B3;
constexpr std::int8_t kCustomPackage = 0x12;
constexpr std::int8_t kLegacyUseWeaponPackage = 0x10;

struct PackageData  // IPackageData: BGSPackageDataBool / Int / Location / Ref / TargetSelector
{
    void* vtable;
    std::uint8_t flags;  // 08: 2 = a Bool's value
    union
    {
        std::int32_t integer;           // 10
        RE::PackageLocation* location;  // 10
        RE::PackageTarget* target;      // 10
    };
};

struct CustomPackageData  // TESCustomPackageData
{
    void* vtable;
    PackageData** values;            // 08: with ids and count a BGSPackageDataList
    std::uint8_t* ids;               // 10
    std::uint16_t count;             // 18
    void* procedureTree;             // 20
    void* names;                     // 28
    RE::TESPackage* templateParent;  // 30: owns the tree when set
};
static_assert(offsetof(CustomPackageData, templateParent) == 0x30);

// As a package made in the Creation Kit does. A copied tree loses which inputs its procedures use, and crashes.
void UseTemplateTree(CustomPackageData* data, const CustomPackageData* source)
{
    data->templateParent = RE::TESForm::GetFormByID<RE::TESPackage>(kUseWeaponTemplate);
    data->procedureTree = source->procedureTree;
}

struct LegacyUseWeaponData  // TESUseWeaponPackageData
{
    void* vtable;
    std::byte* target;          // 08: PackageTarget
    std::byte* targetLocation;  // 10: PackageLocation
    bool alwaysHit;             // 18
    bool doNoDamage;            // 19
    bool crouch;                // 1A
    bool holdFire;              // 1B
    bool volleyFire;            // 1C
    bool repeatFire;            // 1D
    std::uint16_t burst;        // 1E
    std::uint16_t shots;        // 20
};
static_assert(offsetof(LegacyUseWeaponData, shots) == 0x20);

// PackageLocation: type at 08 (0 = near a reference), handle at 18. PackageTarget: type at 00 (0 = a reference,
// 1 = an object), handle or form at 08.
RE::TESObjectREFR* ReferenceAt(const std::byte* data, std::size_t type, std::size_t handle)
{
    if (!data || data[type] != std::byte{ 0 }) return nullptr;
    return reinterpret_cast<const RE::ObjectRefHandle*>(data + handle)->get().get();
}

struct WeaponUse
{
    RE::TESObjectWEAP* weapon;
    RE::TESObjectREFR* location;
    RE::TESObjectREFR* target;
    std::int32_t shots;
    bool crouch;
    bool holdFire;
    bool alwaysHit;
    bool doNoDamage;
};

const CustomPackageData* UseWeaponTemplate()
{
    const auto* package = RE::TESForm::GetFormByID<RE::TESPackage>(kUseWeaponTemplate);
    return package ? reinterpret_cast<const CustomPackageData*>(package->packData) : nullptr;
}

void RunUseWeapon(RE::Actor* actor, const WeaponUse& use)
{
    const auto* source = UseWeaponTemplate();
    if (!source || !actor->currentProcess) return;
    using CreatePackageFn = RE::TESPackage* (*)(std::uint32_t);
    static REL::Relocation<CreatePackageFn> create{ ids::TESPackageCreatePackage };
    auto* package = create(kCustomPackage);
    if (!package || !package->packData) return;
    auto* data = reinterpret_cast<CustomPackageData*>(package->packData);
    using CopyValuesFn = void (*)(void*, const void*);
    static REL::Relocation<CopyValuesFn> copyValues{ ids::BGSPackageDataListCopy };
    copyValues(&data->values, &source->values);
    UseTemplateTree(data, source);
    for (std::uint16_t i = 0; i < data->count; ++i) {
        auto& value = *data->values[i];
        const auto setBool = [&](bool on) { value.flags = static_cast<std::uint8_t>(on ? value.flags | 2 : value.flags & ~2); };
        const auto setReference = [](void* at, RE::TESObjectREFR* ref) { *static_cast<RE::ObjectRefHandle*>(at) = ref ? ref->GetHandle() : RE::ObjectRefHandle{}; };
        switch (data->ids[i]) {
        case 0: {  // Location
            auto* place = reinterpret_cast<std::byte*>(value.location);
            place[0x08] = std::byte{ 0 };
            setReference(place + 0x18, use.location ? use.location : actor);
            break;
        }
        case 1: {  // Weapon to Use
            auto* object = reinterpret_cast<std::byte*>(value.target);
            object[0] = std::byte{ 1 };
            *reinterpret_cast<RE::TESForm**>(object + 8) = use.weapon;
            break;
        }
        case 2: {  // target
            auto* object = reinterpret_cast<std::byte*>(value.target);
            object[0] = std::byte{ 0 };
            *reinterpret_cast<std::uint64_t*>(object + 8) = 0;
            setReference(object + 8, use.target);
            break;
        }
        case 3: setBool(use.alwaysHit); break;
        case 4: setBool(true); break;  // Head-track the Target?
        case 6: setBool(use.crouch); break;
        case 7: setBool(use.doNoDamage); break;
        case 8: setBool(use.holdFire); break;
        case 11: value.integer = use.shots; break;  // Volleys To Fire, of one shot each
        default: break;
        }
    }
    package->data.packFlags |= 6;  // as InitiateKeepAnEyeOnPackage
    package->procedureType = static_cast<RE::PACKAGE_PROCEDURE_TYPE>(-1);  // PutCreatedPackage works it out
    actor->StopCombat();
    actor->PutCreatedPackage(package, true, true, false);
}

// shortcut: the target location (the last GECK argument) is not used, no converted script passes one.
void UseWeapon(Global, RE::Actor* actor, RE::TESObjectWEAP* weapon, RE::TESObjectREFR* location, RE::TESObjectREFR* target,
    std::int32_t shots, bool crouch, bool holdFire, bool alwaysHit, bool doNoDamage, RE::TESObjectREFR*)
{
    if (!actor || !weapon) return;
    const auto id = [](const RE::TESForm* form) { return form ? form->GetFormID() : 0; };
    F4SE::GetTaskInterface()->AddTask([actor = id(actor), weapon, location = id(location), target = id(target),
                                          shots = std::clamp(shots, 0, 0xFFFF), crouch, holdFire, alwaysHit, doNoDamage] {
        const auto ref = [](RE::TESFormID form) { return form ? RE::TESForm::GetFormByID<RE::TESObjectREFR>(form) : nullptr; };
        auto* shooter = RE::TESForm::GetFormByID<RE::Actor>(actor);
        if (shooter) RunUseWeapon(shooter, { weapon, ref(location), ref(target), shots, crouch, holdFire, alwaysHit, doNoDamage });
    });
}

// ---- Ignore crime ------------------------------------------------------------------------------------------------

std::mutex ignoreCrimeLock;
std::unordered_set<RE::TESFormID> ignoreCrime;

using GetIgnoreCrimeFn = bool (*)(RE::Actor*, std::int32_t, RE::Actor*, RE::TESObjectREFR*, std::uint32_t);
GetIgnoreCrimeFn originalGetIgnoreCrime{};

// FO4's IgnoreCrime command is an empty stub, so the flag lives here and Actor::GetIgnoreCrime reads it.
void SetIgnoreCrime(Global, RE::Actor* actor, bool ignore)
{
    if (!actor) return;
    const std::scoped_lock guard(ignoreCrimeLock);
    if (ignore) ignoreCrime.insert(actor->GetFormID());
    else ignoreCrime.erase(actor->GetFormID());
}

// FO4's GetIgnoreCrime condition is a stub too (Script 0x5A4AC0 on AE returns 0).
bool GetIgnoreCrime(Global, RE::Actor* actor)
{
    if (!actor) return false;
    const std::scoped_lock guard(ignoreCrimeLock);
    return ignoreCrime.contains(actor->GetFormID());
}

bool ActorGetIgnoreCrime(RE::Actor* witness, std::int32_t crime, RE::Actor* criminal, RE::TESObjectREFR* target, std::uint32_t gold)
{
    if (criminal && witness) {
        const std::scoped_lock guard(ignoreCrimeLock);
        if (ignoreCrime.contains(witness->GetFormID())) return true;
    }
    return originalGetIgnoreCrime(witness, crime, criminal, target, gold);
}

// ---- Quest delay -----------------------------------------------------------------------------------------------

// FO4 quests have no script delay (FO4's SetQuestDelay only writes QUEST_DATA), so a converted quest's GameMode timer
// asks GetQuestDelay for its interval; a quest without an entry keeps the caller's default.
std::mutex questDelayLock;
std::unordered_map<RE::TESFormID, float> questDelays;

void SetQuestDelay(Global, RE::TESQuest* quest, float delay)
{
    if (!quest) return;
    const std::scoped_lock guard(questDelayLock);
    // GECK delay 0 means the default interval.
    if (delay > 0.0f) questDelays[quest->GetFormID()] = delay;
    else questDelays.erase(quest->GetFormID());
}

std::mutex questStopsLock;
pure::QuestStops questStops;

// Fusion:Geck.StopQuest stops the quest itself when this is false.
bool DeferQuestStop(Global, RE::TESQuest* quest)
{
    if (!quest || !PlayerTalking()) return false;
    const std::scoped_lock guard(questStopsLock);
    questStops.Add(quest->GetFormID());
    spdlog::info("Fusion:Geck: quest {:08X} stops once the player's conversation is over", quest->GetFormID());
    return true;
}

bool HasQuestStops()
{
    const std::scoped_lock guard(questStopsLock);
    return !questStops.quests.empty();
}

// Through Fusion:Geck.StopQuest again, so a conversation that has started since holds them once more.
void TickQuestStops()
{
    if (const auto* ui = RE::UI::GetSingleton(); !ui || ui->GameIsPaused()) return;
    std::vector<std::uint32_t> due;
    {
        const std::scoped_lock guard(questStopsLock);
        due = questStops.Tick(PlayerTalking());
    }
    const auto* game = RE::GameVM::GetSingleton();
    const auto vm = game ? game->GetVM() : nullptr;
    if (!vm) return;
    for (const auto id : due) {
        auto* quest = RE::TESForm::GetFormByID<RE::TESQuest>(id);
        if (!quest) continue;
        spdlog::info("Fusion:Geck: the conversation is over; quest {:08X} stops", id);
        const RE::BSTThreadScrapFunction<bool(RE::BSScrapArray<RE::BSScript::Variable>&)> arguments{ [vm, quest](auto& out) {
            RE::BSScrapArray<RE::BSScript::Variable> values{ 1u };
            fusionframework::papyrus::PackForm(*vm, static_cast<std::uint32_t>(quest->GetFormType()), quest, values[0]);
            out = std::move(values);
            return true;
        } };
        vm->DispatchStaticCall("Fusion:Geck", "StopQuest", arguments, RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>{});
    }
}

float GetQuestDelay(Global, RE::TESQuest* quest, float fallback)
{
    if (!quest) return fallback;
    {
        // FO3/FNV run no GameMode in a conversation; a quest that stopped itself would run its last tick again here.
        constexpr float kStoppingDelay = 3600.0f;
        const std::scoped_lock guard(questStopsLock);
        if (questStops.Has(quest->GetFormID())) return kStoppingDelay;
    }
    const std::scoped_lock guard(questDelayLock);
    const auto found = questDelays.find(quest->GetFormID());
    return found != questDelays.end() ? found->second : fallback;
}

// ---- Items, conditions -------------------------------------------------------------------------------------------

// FNV/FO3 SCPT form type codes; FO3 clothing is FO4 armor.
std::optional<RE::ENUM_FORM_ID> Fo4ItemType(std::int32_t geckType)
{
    switch (geckType) {
    case 24: case 26: return RE::ENUM_FORM_ID::kARMO;
    case 25: return RE::ENUM_FORM_ID::kBOOK;
    case 29: return RE::ENUM_FORM_ID::kINGR;
    case 30: return RE::ENUM_FORM_ID::kLIGH;
    case 31: return RE::ENUM_FORM_ID::kMISC;
    case 40: return RE::ENUM_FORM_ID::kWEAP;
    case 41: return RE::ENUM_FORM_ID::kAMMO;
    case 46: return RE::ENUM_FORM_ID::kKEYM;
    case 47: return RE::ENUM_FORM_ID::kALCH;
    case 49: return RE::ENUM_FORM_ID::kNOTE;
    default: return std::nullopt;
    }
}

// TESObjectREFR::RemoveAllItems (the RemoveAllItems handler) with GECK's type filter and exception list: playable
// items only, and the player keeps keys and (unless asked) quest items.
void RemoveAllTypedItems(Global, RE::TESObjectREFR* from, RE::TESObjectREFR* to, bool keepOwnership, bool removeQuestItems,
    std::int32_t geckType, RE::BGSListForm* except)
{
    if (!from || from == to) return;
    const auto type = Fo4ItemType(geckType);
    if (geckType != 0 && !type) {
        spdlog::warn("Fusion:Geck: RemoveAllTypedItems type {} has no FO4 form type", geckType);
        return;
    }
    if (!from->inventoryList) {
        auto* base = from->GetObjectReference();
        if (auto* container = base ? base->As<RE::TESContainer>() : nullptr) from->CreateInventoryList(container);
    }
    auto* list = from->inventoryList;
    if (!list) return;
    const bool fromPlayer = from == RE::PlayerCharacter::GetSingleton();
    std::vector<RE::TESBoundObject*> items;
    {
        const RE::BSAutoReadLock guard(list->rwLock);
        for (auto& item : list->data) {
            auto* object = item.object;
            if (!object || (type && object->GetFormType() != *type)) continue;
            if (except && except->ContainsItem(object)) continue;
            if (!object->GetPlayable(item.GetInstanceData(0))) continue;
            if (fromPlayer && (object->GetFormType() == RE::ENUM_FORM_ID::kKEYM || (!removeQuestItems && item.IsQuestObject(0)))) {
                continue;
            }
            items.push_back(object);
        }
    }
    for (auto* object : items) {
        RE::TESObjectREFR::RemoveItemData data{ object, 0x7FFFFFFF };
        data.reason = keepOwnership ? RE::ITEM_REMOVE_REASON::kStealing : RE::ITEM_REMOVE_REASON::kNone;
        data.otherContainer = to;
        from->RemoveItem(data);
    }
}

// FO4 still has these GECK condition functions; the script handlers call them with only the action ref set.
bool ConditionById(REL::ID id, RE::TESObjectREFR* subject, void* parameter)
{
    using ConditionFn = bool (*)(RE::ConditionCheckParams&, void*, void*, float&);
    const REL::Relocation<ConditionFn> condition{ id };
    RE::ConditionCheckParams params;
    params.actionRef = subject;
    float result{};
    condition(params, parameter, nullptr, result);
    return result != 0.0f;
}

RE::MagicItem* AsMagicItem(RE::TESForm* form)
{
    if (!form) return nullptr;
    switch (form->GetFormType()) {
    case RE::ENUM_FORM_ID::kSPEL: return static_cast<RE::SpellItem*>(form);
    case RE::ENUM_FORM_ID::kALCH: return static_cast<RE::AlchemyItem*>(form);
    case RE::ENUM_FORM_ID::kENCH: return static_cast<RE::EnchantmentItem*>(form);
    case RE::ENUM_FORM_ID::kINGR: return static_cast<RE::IngredientItem*>(form);
    default: return nullptr;
    }
}

bool IsSpellTarget(Global, RE::Actor* actor, RE::TESForm* spell)
{
    return ConditionById(ids::IsSpellTargetCondition, actor, AsMagicItem(spell));
}

bool IsCombatTarget(Global, RE::Actor* actor, RE::Actor* target)
{
    return ConditionById(ids::IsCombatTargetCondition, actor, target);
}

bool IsCurrentFurnitureRef(Global, RE::Actor* actor, RE::TESObjectREFR* furniture)
{
    return ConditionById(ids::IsCurrentFurnitureRefCondition, actor, furniture);
}

// Fallout3.exe's GetInCell compares the names over the named cell's length: Vault101 also covers Vault101a, and some
// cells only exist to be named ("RC"). FO4's own condition function compares the cell itself.
bool GetInCell(Global, RE::TESObjectREFR* ref, RE::TESObjectCELL* named)
{
    const auto* cell = ref ? ref->GetParentCell() : nullptr;
    if (!cell || !named) return false;
    const char* prefix = named->GetFormEditorID();
    const char* name = cell->GetFormEditorID();
    return cell == named || (prefix && *prefix && name && _strnicmp(name, prefix, std::strlen(prefix)) == 0);
}

// ---- SayToDone with no topic -------------------------------------------------------------------------------------

// GECK `Begin SayToDone` with no topic runs after every line the speaker says. The engine already raises
// TESTopicInfoEvent kEnd for that (the TopicInfo OnEnd fragments); the registered script's B21_SayToDone runs then.
std::mutex sayToDoneLock;
pure::NamedIds sayToDone;

void RegisterForSayToDone(Global, RE::TESObjectREFR* speaker, RE::BSFixedString script)
{
    if (!speaker || script.empty()) return;
    const std::scoped_lock guard(sayToDoneLock);
    sayToDone[speaker->GetFormID()] = script.c_str();
}

void GreetBegan(RE::TESFormID speaker, RE::TESFormID topic);
bool LegacyFallout(const RE::TESForm* form);

// GECK opens the dialogue menu for every line an actor says to the player. Fallout 4 speaks one without answers and opens
// none, so a speaker's `MenuMode 1009` block, which moves it on once the talk is over, never ran: New Vegas' lift robot
// said "Where to?" and showed no floors.
void EndTalkWithoutMenu(RE::TESObjectREFR& speaker)
{
    const auto* topics = RE::MenuTopicManager::GetSingleton();
    if (!speaker.As<RE::Actor>() || !LegacyFallout(&speaker) || !topics || topics->menuOpen) return;
    const auto* game = RE::GameVM::GetSingleton();
    const auto vm = game ? game->GetVM() : nullptr;
    if (!vm) return;
    const auto handle = vm->GetObjectHandlePolicy().GetHandleForObject(static_cast<std::uint32_t>(speaker.GetFormType()), &speaker);
    std::vector<RE::BSFixedString> scripts;
    vm->ForEachBoundObject(handle, [&](RE::BSScript::Object* script) {
        const auto* type = script ? script->GetTypeInfo() : nullptr;
        for (std::uint32_t i = 0; type && i < type->GetNumMemberFuncs(); ++i) {
            const auto& function = type->GetMemberFuncIter()[i].func;
            if (function && _stricmp(function->GetName().c_str(), "OnMenuOpenCloseEvent") == 0) scripts.emplace_back(type->GetName());
        }
        return RE::BSContainer::ForEachResult::kContinue;
    });
    const RE::BSTThreadScrapFunction<bool(RE::BSScrapArray<RE::BSScript::Variable>&)> closed{ [](auto& out) {
        RE::BSScrapArray<RE::BSScript::Variable> values{ 2u };
        values[0] = RE::BSFixedString("DialogueMenu");
        values[1] = false;
        out = std::move(values);
        return true;
    } };
    if (!scripts.empty()) spdlog::info("Fusion:Geck: {:08X} said its line without the dialogue menu; its script hears the talk is over", speaker.GetFormID());
    for (const auto& script : scripts) vm->DispatchMethodCall(handle, script, "OnMenuOpenCloseEvent", closed, RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>{});
}

class SayToDoneSink final : public RE::BSTEventSink<RE::TESTopicInfoEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESTopicInfoEvent& a_event, RE::BSTEventSource<RE::TESTopicInfoEvent>*) override
    {
        auto* speaker = a_event.speakerRef.get();
        if (!speaker) return RE::BSEventNotifyControl::kContinue;
        const bool ended = a_event.eventType == RE::TESTopicInfoEvent::EventType::kEnd;
        if (const auto* info = RE::TESForm::GetFormByID<RE::TESTopicInfo>(a_event.topicInfoFormID); info && info->parentTopic) {
            if (!ended) {
                GreetBegan(speaker->GetFormID(), info->parentTopic->GetFormID());
                TalkBegan(speaker->GetFormID(), info);
            }
            const std::scoped_lock guard(linesLock);
            if (const auto found = lines.find(speaker->GetFormID()); found != lines.end())
                found->second.Heard(info->parentTopic->GetFormID(), info->GetFormID(), ended);
            if (ended && info->parentTopic->GetFormID() == conversationTopic) conversation.Ended();
        }
        if (!ended) return RE::BSEventNotifyControl::kContinue;
        EndTalkWithoutMenu(*speaker);
        std::string script;
        {
            const std::scoped_lock guard(sayToDoneLock);
            const auto found = sayToDone.find(speaker->GetFormID());
            if (found == sayToDone.end()) return RE::BSEventNotifyControl::kContinue;
            script = found->second;
        }
        const auto* game = RE::GameVM::GetSingleton();
        const auto vm = game ? game->GetVM() : nullptr;
        if (!vm) return RE::BSEventNotifyControl::kContinue;
        const auto handle = vm->GetObjectHandlePolicy().GetHandleForObject(static_cast<std::uint32_t>(speaker->GetFormType()), speaker);
        const RE::BSTThreadScrapFunction<bool(RE::BSScrapArray<RE::BSScript::Variable>&)> noArguments{ [](auto&) { return true; } };
        vm->DispatchMethodCall(handle, RE::BSFixedString(script), "B21_SayToDone", noArguments, RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>{});
        return RE::BSEventNotifyControl::kContinue;
    }
};

// ---- OnPackageStart / OnPackageEnd / OnPackageChange -------------------------------------------------------------

// Actor, ReferenceAlias and RefCollectionAlias declare these events, but FO4 sends an actor's scripts the Package
// script's names (OnStart, OnEnd, OnChange) instead, so without this no script ever receives them.
bool LegacyFallout(const RE::TESForm* form)
{
    const auto* file = form->GetFile(0);
    if (!file) return false;
    const std::string name{ file->GetFilename() };
    return _stricmp(name.c_str(), "FO3.esm") == 0 || _stricmp(name.c_str(), "FNV.esm") == 0;
}

// Diagnostics for converted quests that wait on a force greet. A force greet waits while the player's
// aiConversationRunning is set, while the dialogue menu counts as open, or while the player's greeting bit (0xDFD & 0x10,
// set by AIProcess::ProcessGreet_High for a line aimed at the player; OG and AE) is set. 0xE00 is logged raw: OG and AE
// test its 0x40 bit beside them.
struct GreetGates
{
    int conversation{};  // 0 none, 1 Fusion:Geck's marker, 2 an engine dialogue package
    bool menu{};
    bool greeting{};
    std::uint8_t byteE00{};
    bool operator==(const GreetGates&) const = default;
};
GreetGates greetGates;

GreetGates ReadGreetGates(RE::PlayerCharacter& player)
{
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(&player);
    const auto* topics = RE::MenuTopicManager::GetSingleton();
    const auto* running = player.aiConversationRunning;
    return { .conversation = !running ? 0 : running == reinterpret_cast<RE::DialoguePackage*>(&player) ? 1 : 2,
        .menu = topics && topics->menuOpen,
        .greeting = (bytes[0xDFD] & 0x10) != 0,
        .byteE00 = bytes[0xE00] };
}

void LogGreetGates()
{
    auto* player = RE::PlayerCharacter::GetSingleton();
    if (!player) return;
    const GreetGates now = ReadGreetGates(*player);
    if (now == greetGates) return;
    greetGates = now;
    static constexpr std::array conversations{ "none", "Fusion:Geck's hold", "an engine dialogue package" };
    spdlog::info("Fusion:Geck: force greet gates: conversation {}, dialogue menu {}, greeting bit {}, player byte E00 {:02X}",
        conversations[now.conversation], now.menu ? "open" : "closed", now.greeting ? "set" : "clear", now.byteE00);
}

// FO4's force greet (BGSProcedureDialogueExecState::ProcessHigh) waits for those gates, then completes its node and
// only queues the greeting, which Actor::StartGreetingPlayer and AIProcess::ProcessGreet_High can still drop unsaid
// (the speaker still counts as talking, its last line still loads). The package stays current and done, so nothing
// asks again. ProcessGreet_High sets the player's greeting bit before it drops one, and only a line's end resets it,
// so a dropped greeting also holds every force greet after it. Restarting the package instead would run its Begin
// fragment twice.
std::mutex greetsLock;
std::unordered_map<RE::TESFormID, pure::ForceGreetRetry> greets;
std::atomic_bool anyGreets{};

using QueueActorGreetPlayerFn = void (*)(RE::TaskQueueInterface*, RE::Actor*, RE::TESTopicInfo*);
QueueActorGreetPlayerFn originalQueueActorGreetPlayer{};

// The converter gives only a person whose talk has answers a second copy of each greeting for force greets. Everyone
// else's greetings pass for an activated person alone, so FO4's force greet finds no line and ends in silence.
// FO4 can pick a schedule's force greet again as soon as it is done, FO3 runs it once: only another package or a
// script's order lets it greet again. A line with a scene and no data of its own opens the talk menu, it says nothing.
std::unordered_map<RE::TESFormID, RE::TESFormID> plainGreets;

RE::TESTopicInfo* GreetingWhenActivated(RE::Actor* actor, const RE::TESPackage* package)
{
    auto* high = actor->currentProcess ? actor->currentProcess->high : nullptr;
    if (!high) return nullptr;
    if (!RunsScriptPackage(actor, package)) {
        const std::scoped_lock guard(greetsLock);
        if (const auto found = plainGreets.find(actor->GetFormID()); found != plainGreets.end() && found->second == package->GetFormID()) return nullptr;
    }
    using GetTopicInfoForPlayerGreetingFn = RE::TESTopicInfo* (*)(RE::TESObjectREFR*);
    static REL::Relocation<GetTopicInfoForPlayerGreetingFn> getInfo{ ids::TESObjectREFRGetTopicInfoForPlayerGreeting };
    high->playerActivated = true;
    auto* info = getInfo(actor);
    high->playerActivated = false;
    if (!info || !info->parentTopic || (info->IsStartSceneOnEnd() && !info->dataInfo)) return nullptr;
    spdlog::info("Fusion:Geck: {:08X}'s force greet {:08X} says the greeting {:08X} of an activated person", actor->GetFormID(), package->GetFormID(), info->GetFormID());
    const std::scoped_lock guard(greetsLock);
    plainGreets[actor->GetFormID()] = package->GetFormID();
    // The converter's greeting only names the line it stands for. AIProcess::ProcessGreet would say nothing for it.
    return info->dataInfo && info->dataInfo->parentTopic ? info->dataInfo : info;
}

// Runs on the actor update threads. A force greet with no line to say queues none: that one is never asked again.
void QueueActorGreetPlayer(RE::TaskQueueInterface* queue, RE::Actor* actor, RE::TESTopicInfo* info)
{
    auto* package = actor ? CurrentPackage(actor) : nullptr;
    if (package && !LegacyFallout(package)) package = nullptr;
    // The greet is over once it is queued, and the change to the next package cuts the line off before it begins. So
    // TickGreets says it after that change.
    if (auto* plain = package && !info ? GreetingWhenActivated(actor, package) : nullptr) {
        const std::scoped_lock guard(greetsLock);
        greets[actor->GetFormID()] = { .package = package->GetFormID(), .topic = plain->parentTopic->GetFormID(), .info = plain->GetFormID(), .queued = false, .plain = true };
        anyGreets = true;
    }
    if (package && info && info->parentTopic) {
        const std::scoped_lock guard(greetsLock);
        greets[actor->GetFormID()] = { .package = package->GetFormID(), .topic = info->parentTopic->GetFormID(), .info = info->GetFormID() };
        anyGreets = true;
    }
    originalQueueActorGreetPlayer(queue, actor, info);
}

void GreetBegan(RE::TESFormID speaker, RE::TESFormID topic)
{
    if (!anyGreets) return;
    const std::scoped_lock guard(greetsLock);
    if (const auto found = greets.find(speaker); found != greets.end() && found->second.topic == topic) greets.erase(found);
    anyGreets = !greets.empty();
}

bool CanForceGreet(RE::PlayerCharacter* player)
{
    using CanForceGreetFn = bool (*)(RE::PlayerCharacter*);
    static REL::Relocation<CanForceGreetFn> canForceGreet{ ids::PlayerCharacterGetCanForceGreet };
    return canForceGreet(player);
}

void ResetPlayerGreetFlag(RE::PlayerCharacter* player)
{
    using ResetPlayerGreetFlagFn = void (*)(RE::PlayerCharacter*);
    static REL::Relocation<ResetPlayerGreetFlagFn> reset{ ids::PlayerCharacterResetPlayerGreetFlag };
    reset(player);
}

// The queued greeting looks its line up again as if nobody had activated the speaker, and one without answers has none then.
void StartGreeting(RE::Actor* actor, RE::TESTopicInfo* info)
{
    using StartGreetingPlayerFn = bool (*)(RE::Actor*, RE::TESTopicInfo*, bool);
    static REL::Relocation<StartGreetingPlayerFn> startGreetingPlayer{ ids::ActorStartGreetingPlayer };
    startGreetingPlayer(actor, info, false);
}

void TickGreets()
{
    auto* player = RE::PlayerCharacter::GetSingleton();
    const auto* topics = RE::MenuTopicManager::GetSingleton();
    if (const auto* ui = RE::UI::GetSingleton(); !ui || ui->GameIsPaused() || !player || !topics) return;
    const GreetGates gates = ReadGreetGates(*player);
    const bool playerBusy = gates.conversation || gates.menu || gates.greeting || (gates.byteE00 & 0x40) || !CanForceGreet(player);
    std::vector<std::tuple<RE::Actor*, RE::TESTopicInfo*, bool>> due;
    std::vector<RE::Actor*> unsaid;
    {
        const std::scoped_lock guard(greetsLock);
        for (auto it = greets.begin(); it != greets.end();) {
            auto* actor = RE::TESForm::GetFormByID<RE::Actor>(it->first);
            auto* info = RE::TESForm::GetFormByID<RE::TESTopicInfo>(it->second.info);
            const auto* package = actor && actor->currentProcess && actor->Get3D() && !actor->IsDead(false) ? CurrentPackage(actor) : nullptr;
            // Said after all, or the package is over: its conditions failed, or the actor went.
            if (!info || !package || (package->GetFormID() != it->second.package && !it->second.plain) || topics->IsCurrentSpeaker(actor->GetHandle())) {
                it = greets.erase(it);
                continue;
            }
            auto act = it->second.Tick(playerBusy, actor->IsTalking());
            if (act == pure::ForceGreetRetry::Act::kRetry && !info->objConditions(actor, player)) act = pure::ForceGreetRetry::Act::kForget;
            if (act == pure::ForceGreetRetry::Act::kDropped) {
                spdlog::info("Fusion:Geck: {:08X} never began force greet {:08X}'s line {:08X}; it waits for the player again",
                    it->first, it->second.package, it->second.info);
                if (gates.greeting && !gates.menu && player->dialogueItemTarget == actor->GetHandle()) ResetPlayerGreetFlag(player);
            } else if (act == pure::ForceGreetRetry::Act::kRetry) {
                due.emplace_back(actor, info, it->second.plain);
            } else if (act == pure::ForceGreetRetry::Act::kForget) {
                spdlog::info("Fusion:Geck: {:08X} gives up force greet {:08X}", it->first, it->second.package);
                if (it->second.plain) unsaid.push_back(actor);
                it = greets.erase(it);
                continue;
            }
            ++it;
        }
        anyGreets = !greets.empty();
    }
    // Outside the lock: the greeting can begin at once, and its event lands in GreetBegan.
    for (const auto& [actor, info, plain] : due) {
        if (plain) StartGreeting(actor, info);
        else originalQueueActorGreetPlayer(RE::TaskQueueInterface::GetSingleton(), actor, info);
    }
    // A script waiting for the end of a talk that never began refuses every later one: New Vegas' lift robot stayed silent for good.
    for (auto* actor : unsaid) EndTalkWithoutMenu(*actor);
}

class PackageSink final : public RE::BSTEventSink<RE::TESPackageEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESPackageEvent& a_event, RE::BSTEventSource<RE::TESPackageEvent>*) override
    {
        auto* actor = a_event.actorRef.get();
        auto* game = RE::GameVM::GetSingleton();
        const auto vm = game ? game->GetVM() : nullptr;
        if (!actor || !vm) return RE::BSEventNotifyControl::kContinue;
        using Type = RE::TESPackageEvent::EventType;
        const Type type = a_event.eventType.get();
        NotePackageEvent(actor->GetFormID(), a_event.packageFormID, type == Type::kEnd);
        if (type != Type::kBegin) ScriptPackageOver(actor->GetFormID(), a_event.packageFormID);
        else {
            const std::scoped_lock guard(greetsLock);
            if (const auto found = plainGreets.find(actor->GetFormID()); found != plainGreets.end() && found->second != a_event.packageFormID) plainGreets.erase(found);
        }
        const RE::BSFixedString name = type == Type::kBegin ? "OnPackageStart" : type == Type::kEnd ? "OnPackageEnd" : "OnPackageChange";
        auto* package = RE::TESForm::GetFormByID<RE::TESPackage>(a_event.packageFormID);
        if (auto* player = RE::PlayerCharacter::GetSingleton(); package && LegacyFallout(package) && player &&
                                                                 actor->GetPosition().GetDistance(player->GetPosition()) < 4096.0F) {
            spdlog::info("Fusion:Geck: {:08X} {} package {:08X}", actor->GetFormID(),
                type == Type::kBegin ? "starts" : type == Type::kEnd ? "ends" : "changes from", package->GetFormID());
        }
        const RE::BSTThreadScrapFunction<bool(RE::BSScrapArray<RE::BSScript::Variable>&)> arguments{ [=](RE::BSScrapArray<RE::BSScript::Variable>& out) {
            RE::BSScrapArray<RE::BSScript::Variable> values{ 1 };
            if (package) fusionframework::papyrus::PackForm(*vm, RE::BSScript::GetVMTypeID<RE::TESPackage>(), package, values[0]);
            out = std::move(values);
            return true;
        } };
        const RE::BSTThreadScrapFunction<bool(const RE::BSTSmartPointer<RE::BSScript::Object>&)> all{ [](const auto&) { return true; } };
        const auto handle = vm->GetObjectHandlePolicy().GetHandleForObject(static_cast<std::uint32_t>(actor->GetFormType()), actor);
        game->SendEventToObjectAndRelated(handle, name, arguments, all, RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>{});
        return RE::BSEventNotifyControl::kContinue;
    }
};

// ---- Disposition ---------------------------------------------------------------------------------------------------

// FO4 actors have no disposition: the GECK value per (actor, target) lives here; Fusion:Geck.SetDisposition also moves
// the FO4 relationship rank the converted GetDisposition conditions read.
struct DispositionEntry
{
    RE::TESFormID actor;
    RE::TESFormID target;
    std::int32_t value;
};

std::mutex dispositionLock;
std::map<std::pair<RE::TESFormID, RE::TESFormID>, std::int32_t> dispositions;

std::int32_t GetStoredDisposition(Global, RE::Actor* actor, RE::Actor* target)
{
    if (!actor || !target) return -1;
    const std::scoped_lock guard(dispositionLock);
    const auto found = dispositions.find({ actor->GetFormID(), target->GetFormID() });
    return found != dispositions.end() ? found->second : -1;
}

void StoreDisposition(Global, RE::Actor* actor, RE::Actor* target, std::int32_t value)
{
    if (!actor || !target) return;
    const std::scoped_lock guard(dispositionLock);
    dispositions[{ actor->GetFormID(), target->GetFormID() }] = std::clamp(value, 0, 100);
}

std::int32_t DispositionRank(Global, std::int32_t disposition)
{
    return pure::DispositionRank(disposition);
}

// ---- Quest objects -----------------------------------------------------------------------------------------------

// FO4 quest items come from alias flags (ExtraDataList::HasQuestObjectAlias); GECK SetQuestObject flags the base form.
// BGSInventoryItem::IsQuestObject is what barter, container transfer, RemoveAllItems and combat inventory ask.
std::mutex questObjectLock;
std::unordered_set<RE::TESFormID> questObjects;
std::atomic<bool> anyQuestObject{};

using IsQuestObjectFn = bool (*)(RE::BGSInventoryItem*, std::uint32_t);
IsQuestObjectFn originalIsQuestObject{};

bool InventoryItemIsQuestObject(RE::BGSInventoryItem* item, std::uint32_t stack)
{
    if (originalIsQuestObject(item, stack)) return true;
    if (!anyQuestObject.load(std::memory_order_relaxed) || !item || !item->object) return false;
    const std::scoped_lock guard(questObjectLock);
    return questObjects.contains(item->object->GetFormID());
}

void SetQuestObject(Global, RE::TESForm* item, bool questObject)
{
    if (!item) return;
    const std::scoped_lock guard(questObjectLock);
    if (questObject) questObjects.insert(item->GetFormID());
    else questObjects.erase(item->GetFormID());
    anyQuestObject = !questObjects.empty();
}

// ---- Fatigue -----------------------------------------------------------------------------------------------------

// FNV fatigue: a pool per actor (FO4's Fatigue AV is Survival tiredness, so it is not used). At or below 0 the actor is
// knocked out and stays down until fatigue regenerates above 0; AIProcess::UpdateKnockState is held for it meanwhile.
struct FatigueEntry
{
    RE::TESFormID actor;
    pure::Fatigue fatigue;
};

std::mutex fatigueLock;
std::unordered_map<RE::TESFormID, pure::Fatigue> fatigues;
std::atomic<bool> anyFatigue{};

float GameHours(float* timeScale)
{
    const auto* calendar = RE::Calendar::GetSingleton();
    *timeScale = calendar && calendar->timeScale ? calendar->timeScale->value : 0.0F;
    return calendar ? calendar->GetHoursPassed() : 0.0F;
}

float DerivedFatigue(RE::Actor& actor)
{
    const auto* values = RE::ActorValue::GetSingleton();
    const float endurance = values && values->endurance ? actor.GetActorValue(*values->endurance) : 0.0F;
    return pure::DerivedFatigue(endurance, actor.GetLevel());
}

// The actor's entry regenerated to now; created on first use. Call with fatigueLock held.
pure::Fatigue& FatigueOf(RE::Actor& actor)
{
    float timeScale{};
    const float hours = GameHours(&timeScale);
    auto [entry, created] = fatigues.try_emplace(actor.GetFormID(), pure::Fatigue{ .stampHours = hours });
    if (!created) pure::Regenerate(entry->second, hours, timeScale);
    anyFatigue = true;
    return entry->second;
}

float CurrentFatigue(RE::Actor& actor, const pure::Fatigue& fatigue)
{
    return DerivedFatigue(actor) + fatigue.modifier - fatigue.damage;
}

float GetFatigue(Global, RE::Actor* actor)
{
    if (!actor) return 0.0F;
    const std::scoped_lock guard(fatigueLock);
    return CurrentFatigue(*actor, FatigueOf(*actor));
}

float GetBaseFatigue(Global, RE::Actor* actor)
{
    if (!actor) return 0.0F;
    const std::scoped_lock guard(fatigueLock);
    const auto found = fatigues.find(actor->GetFormID());
    return DerivedFatigue(*actor) + (found != fatigues.end() ? found->second.modifier : 0.0F);
}

// Main thread (non-tasklet natives). The knockdown is FO4's PushActorAway at magnitude 0, which ragdolls in place; it
// runs outside the lock, which the knock-state detour takes.
template <class Change>
void ChangeFatigue(RE::Actor* actor, Change&& change)
{
    if (!actor) return;
    bool knockOut{};
    {
        const std::scoped_lock guard(fatigueLock);
        auto& fatigue = FatigueOf(*actor);
        change(fatigue, DerivedFatigue(*actor));
        const bool spent = CurrentFatigue(*actor, fatigue) <= 0.0F;
        knockOut = spent && !fatigue.knockedOut && !actor->IsDead(false);
        fatigue.knockedOut = spent;
    }
    if (knockOut) Run({}, actor, std::format("PushActorAway {:08X} 0", actor->GetFormID()));
}

void DamageFatigue(Global, RE::Actor* actor, float amount)
{
    ChangeFatigue(actor, [amount](pure::Fatigue& fatigue, float) { fatigue.damage += amount; });
}

void RestoreFatigue(Global, RE::Actor* actor, float amount)
{
    ChangeFatigue(actor, [amount](pure::Fatigue& fatigue, float) { fatigue.damage = std::max(0.0F, fatigue.damage - amount); });
}

// GECK ModAV / SetAV change the base; ForceAV sets the current value.
void ModFatigue(Global, RE::Actor* actor, float amount)
{
    ChangeFatigue(actor, [amount](pure::Fatigue& fatigue, float) { fatigue.modifier += amount; });
}

void SetBaseFatigue(Global, RE::Actor* actor, float value)
{
    ChangeFatigue(actor, [value](pure::Fatigue& fatigue, float derived) { fatigue.modifier = value - derived; });
}

void ForceFatigue(Global, RE::Actor* actor, float value)
{
    ChangeFatigue(actor, [value](pure::Fatigue& fatigue, float derived) { fatigue.damage = derived + fatigue.modifier - value; });
}

using UpdateKnockStateFn = std::uintptr_t (*)(RE::AIProcess*, RE::Actor*);
UpdateKnockStateFn originalUpdateKnockState{};

// Runs on the actor update threads.
std::uintptr_t UpdateKnockState(RE::AIProcess* process, RE::Actor* actor)
{
    constexpr std::uint32_t kExplode = 1, kOut = 3;
    if (actor && anyFatigue.load(std::memory_order_relaxed)) {
        const auto state = static_cast<RE::ActorState*>(actor)->knockState;
        if (state == kExplode || state == kOut) {
            const std::scoped_lock guard(fatigueLock);
            if (const auto found = fatigues.find(actor->GetFormID()); found != fatigues.end() && found->second.knockedOut) {
                float timeScale{};
                pure::Regenerate(found->second, GameHours(&timeScale), timeScale);
                if (CurrentFatigue(*actor, found->second) <= 0.0F) return 0;
                found->second.knockedOut = 0;
            }
        }
    }
    return originalUpdateKnockState(process, actor);
}

using CheckforNewPackageFn = bool (*)(RE::AIProcess*, RE::Actor*, bool);
CheckforNewPackageFn originalCheckforNewPackage{};

// Runs on the actor update threads.
bool CheckforNewPackage(RE::AIProcess* process, RE::Actor* actor, bool force)
{
    if (actor && anyTalkers.load(std::memory_order_relaxed)) {
        const std::scoped_lock guard(talkersLock);
        if (talkers.contains(actor->GetFormID())) return false;
    }
    if (actor && greet::Holds(actor)) return false;
    return originalCheckforNewPackage(process, actor, force);
}

// ---- Activation sound ----------------------------------------------------------------------------------------------

// GECK SetNoActivationSound: the global sound played when something cannot be activated. FO4 keeps the same global
// (TESAudio::SetNoActivationSound); None makes the engine fall back to its default object.
RE::TESFormID noActivationSound{};

void ApplyNoActivationSound()
{
    using SetFn = void (*)(RE::BGSSoundDescriptorForm*);
    static REL::Relocation<SetFn> set{ ids::TESAudioSetNoActivationSound };
    auto* sound = noActivationSound ? RE::TESForm::GetFormByID(noActivationSound) : nullptr;
    set(sound && sound->GetFormType() == RE::ENUM_FORM_ID::kSNDR ? static_cast<RE::BGSSoundDescriptorForm*>(sound) : nullptr);
}

void SetNoActivationSound(Global, RE::TESForm* sound)
{
    noActivationSound = sound ? sound->GetFormID() : 0;
    ApplyNoActivationSound();
}

void ClearNoActivationSound(Global)
{
    SetNoActivationSound({}, nullptr);
}

// ---- Music ---------------------------------------------------------------------------------------------------------

// GECK PlayMusic plays one selection of its type (FNV music marked to loop keeps looping), a later PlayMusic replaces
// it, and scripts call it every frame to keep it queued. FO4's MusicType.Add keeps a type on the music stack until
// Remove, pushes another stack entry per call and saves the type with the game, so this posts the stack events itself
// and ends the selection in DoUpdate.
std::atomic<RE::BSIMusicType*> scriptedMusic{};

enum class MusicMessage : std::int32_t
{
    kAdd = 0,
    kRemove = 1,
    kRemoveImmediate = 2,
};

void PostMusic(RE::BSIMusicType* type, MusicMessage message)
{
    struct MusicEvent  // BSMusicEvent
    {
        RE::BSIMusicType* type;
        MusicMessage message;
        const char* debugMessage;
    };
    static REL::Relocation<void (*)(const MusicEvent&)> process{ ids::BSMusicEventProcessEvent };
    process(MusicEvent{ type, message, "Fusion:Geck PlayMusic" });
}

void PlayMusic(Global, RE::BGSMusicType* type)
{
    if (!type) return;
    auto* const previous = scriptedMusic.exchange(type);
    if (previous == type) return;
    if (previous) PostMusic(previous, MusicMessage::kRemove);
    PostMusic(type, MusicMessage::kAdd);
}

using MusicTypeDoUpdateFn = void (*)(RE::BSIMusicType*);
MusicTypeDoUpdateFn originalMusicTypeDoUpdate{};

// BSMusicManager::Update runs it on the current type under the music lock. The stack holds the type itself once per
// Add, so the location's or combat's entry of the same type plays on after the scripted one is gone.
void MusicTypeDoUpdate(RE::BSIMusicType* type)
{
    if (type != scriptedMusic.load()) return originalMusicTypeDoUpdate(type);
    const auto flags = type->flags;
    type->flags = pure::ScriptedMusicFlags(flags);
    originalMusicTypeDoUpdate(type);
    type->flags = (type->flags & ~pure::kPlaysOneSelection) | (flags & pure::kPlaysOneSelection);
    if (auto* expected = type; pure::ScriptedSelectionEnded(flags, type->flags)) scriptedMusic.compare_exchange_strong(expected, nullptr);
}

template <class T>
void WriteIds(const F4SE::SerializationInterface* serialization, std::uint32_t type, const std::vector<T>& values, const char* what)
{
    if (!values.empty() && !serialization->WriteRecord(type, kRecordVersion, values.data(), static_cast<std::uint32_t>(values.size() * sizeof(T)))) {
        spdlog::error("Fusion:Geck: {} co-save write failed", what);
    }
}

template <class T>
std::optional<std::vector<T>> ReadArray(const F4SE::SerializationInterface* serialization, std::uint32_t version, std::uint32_t length, const char* what)
{
    if (version != kRecordVersion || length % sizeof(T) != 0) {
        spdlog::error("Fusion:Geck: {} record v{} ({} bytes) unreadable", what, version, length);
        return std::nullopt;
    }
    std::vector<T> values(length / sizeof(T));
    if (serialization->ReadRecordData(values.data(), length) != length) return std::nullopt;
    return values;
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    vm.BindNativeMethod(kScript, "Eval", Eval, false, false);
    vm.BindNativeMethod(kScript, "EvalInt", EvalInt, false, false);
    vm.BindNativeMethod(kScript, "Run", Run, false, false);
    vm.BindNativeMethod(kScript, "Arg", Arg, true, false);
    vm.BindNativeMethod(kScript, "EssentialDeathReload", EssentialDeathReload, false, false);
    vm.BindNativeMethod(kScript, "IncrementScriptedChallenge", IncrementScriptedChallenge, true, false);
    vm.BindNativeMethod(kScript, "UnlockChallenge", UnlockChallenge, true, false);
    vm.BindNativeMethod(kScript, "GetChallengeCompleted", GetChallengeCompleted, true, false);
    vm.BindNativeMethod(kScript, "RemoveRecurringFromChallenge", RemoveRecurringFromChallenge, true, false);
    vm.BindNativeMethod(kScript, "RecordInChargen", RecordInChargen, true, false);
    vm.BindNativeMethod(kScript, "GetInCharGen", GetInCharGen, true, false);
    vm.BindNativeMethod(kScript, "IsImageSpaceActive", IsImageSpaceActive, false, false);
    vm.BindNativeMethod(kScript, "GetForceSneak", GetForceSneak, false, false);
    vm.BindNativeMethod(kScript, "GetForceRun", GetForceRun, false, false);
    vm.BindNativeMethod(kScript, "GetParentRef", GetParentRef, false, false);
    vm.BindNativeMethod(kScript, "ScriptEffectElapsedSeconds", ScriptEffectElapsedSeconds, false, false);
    vm.BindNativeMethod(kScript, "SetMerchantContainer", SetMerchantContainer, false, false);
    vm.BindNativeMethod(kScript, "ShowSleepWaitMenu", ShowSleepWaitMenu, false, false);
    vm.BindNativeMethod(kScript, "IsPlayerTagSkill", IsPlayerTagSkill, false, false);
    vm.BindNativeMethod(kScript, "SetPlayerTagSkill", SetPlayerTagSkill, false, false);
    vm.BindNativeMethod(kScript, "DisablePlayerControls", DisablePlayerControls, false, false);
    vm.BindNativeMethod(kScript, "EnablePlayerControls", EnablePlayerControls, false, false);
    vm.BindNativeMethod(kScript, "EnableFastTravel", EnableFastTravel, false, false);
    vm.BindNativeMethod(kScript, "EvaluatePackage", EvaluatePackage, false, false);
    vm.BindNativeMethod(kScript, "AddScriptPackage", AddScriptPackage, false, false);
    vm.BindNativeMethod(kScript, "RemoveScriptPackage", RemoveScriptPackage, false, false);
    vm.BindNativeMethod(kScript, "StartConversation", StartConversation, false, false);
    vm.BindNativeMethod(kScript, "SayReply", SayReply, false, false);
    vm.BindNativeMethod(kScript, "SayToActor", SayToActor, false, false);
    vm.BindNativeMethod(kScript, "IsAnimPlaying", IsAnimPlaying, false, false);
    vm.BindNativeMethod(kScript, "GetTalkedToPC", GetTalkedToPC, false, false);
    vm.BindNativeMethod(kScript, "SetTalkingActivatorActor", SetTalkingActivatorActor, false, false);
    vm.BindNativeMethod(kScript, "UseWeapon", UseWeapon, false, false);
    vm.BindNativeMethod(kScript, "SetIgnoreCrime", SetIgnoreCrime, false, false);
    vm.BindNativeMethod(kScript, "GetIgnoreCrime", GetIgnoreCrime, false, false);
    vm.BindNativeMethod(kScript, "SetQuestDelay", SetQuestDelay, true, false);
    // Every converted quest's GameMode tick reads this, so it skips the main-thread hop (it only touches the locked map).
    vm.BindNativeMethod(kScript, "GetQuestDelay", GetQuestDelay, true, false);
    vm.BindNativeMethod(kScript, "DeferQuestStop", DeferQuestStop, true, false);
    vm.BindNativeMethod(kScript, "RemoveAllTypedItems", RemoveAllTypedItems, false, false);
    vm.BindNativeMethod(kScript, "IsSpellTarget", IsSpellTarget, false, false);
    vm.BindNativeMethod(kScript, "IsCombatTarget", IsCombatTarget, false, false);
    vm.BindNativeMethod(kScript, "IsCurrentFurnitureRef", IsCurrentFurnitureRef, false, false);
    vm.BindNativeMethod(kScript, "GetInCell", GetInCell, false, false);
    vm.BindNativeMethod(kScript, "RegisterForSayToDone", RegisterForSayToDone, true, false);
    vm.BindNativeMethod(kScript, "GetStoredDisposition", GetStoredDisposition, true, false);
    vm.BindNativeMethod(kScript, "StoreDisposition", StoreDisposition, true, false);
    vm.BindNativeMethod(kScript, "DispositionRank", DispositionRank, true, false);
    vm.BindNativeMethod(kScript, "SetQuestObject", SetQuestObject, true, false);
    vm.BindNativeMethod(kScript, "GetFatigue", GetFatigue, false, false);
    vm.BindNativeMethod(kScript, "GetBaseFatigue", GetBaseFatigue, false, false);
    vm.BindNativeMethod(kScript, "DamageFatigue", DamageFatigue, false, false);
    vm.BindNativeMethod(kScript, "RestoreFatigue", RestoreFatigue, false, false);
    vm.BindNativeMethod(kScript, "ModFatigue", ModFatigue, false, false);
    vm.BindNativeMethod(kScript, "SetBaseFatigue", SetBaseFatigue, false, false);
    vm.BindNativeMethod(kScript, "ForceFatigue", ForceFatigue, false, false);
    vm.BindNativeMethod(kScript, "SetNoActivationSound", SetNoActivationSound, false, false);
    vm.BindNativeMethod(kScript, "ClearNoActivationSound", ClearNoActivationSound, false, false);
    vm.BindNativeMethod(kScript, "PlayMusic", PlayMusic, false, false);
    spdlog::info("Fusion:Geck natives bound");
    return true;
}

// FNV/FO3 scripts disable the player's controls and leave the conversation that follows to give them back: ED-E's
// repair (EDEScriptDisabled) calls DisablePlayerControls, she force-greets, and nothing calls EnablePlayerControls.
// Our layer outlives dialogue, so it clears when a conversation opens; a result script that disables them again
// during the talk keeps that.
class DialogueControlsSink final : public RE::BSTEventSink<RE::MenuOpenCloseEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent& a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
    {
        if (a_event.opening && controls.disabledUserEvents && a_event.menuName == RE::DialogueMenu::MENU_NAME) {
            controls.disabledUserEvents = 0;
            ApplyControls();
        }
        return RE::BSEventNotifyControl::kContinue;
    }
};

SayToDoneSink sayToDoneSink;
PackageSink packageSink;
DialogueControlsSink dialogueControlsSink;

void Install()
{
    if (!fusionframework::hooks::Install(
            { ids::ActorGetIgnoreCrime, reinterpret_cast<void*>(&ActorGetIgnoreCrime), reinterpret_cast<void**>(&originalGetIgnoreCrime) },
            "Fusion:Geck SetIgnoreCrime")) {
        spdlog::error("Fusion:Geck SetIgnoreCrime hook unavailable");
    }
    if (!fusionframework::hooks::Install({ RE::ID::BGSInventoryItem::IsQuestObject, reinterpret_cast<void*>(&InventoryItemIsQuestObject),
                                             reinterpret_cast<void**>(&originalIsQuestObject) },
            "Fusion:Geck SetQuestObject")) {
        spdlog::error("Fusion:Geck SetQuestObject hook unavailable");
    }
    if (!fusionframework::hooks::Install(
            { ids::AIProcessUpdateKnockState, reinterpret_cast<void*>(&UpdateKnockState), reinterpret_cast<void**>(&originalUpdateKnockState) },
            "Fusion:Geck fatigue knockout")) {
        spdlog::error("Fusion:Geck fatigue knockout hook unavailable; spent actors get up as FO4 decides");
    }
    if (!fusionframework::hooks::Install(
            { ids::AIProcessCheckforNewPackage, reinterpret_cast<void*>(&CheckforNewPackage), reinterpret_cast<void**>(&originalCheckforNewPackage) },
            "Fusion:Geck conversation packages")) {
        spdlog::error("Fusion:Geck conversation package hook unavailable; actors change package mid-conversation");
    }
    if (!fusionframework::hooks::Install(
            { ids::BGSMusicTypeDoUpdate, reinterpret_cast<void*>(&MusicTypeDoUpdate), reinterpret_cast<void**>(&originalMusicTypeDoUpdate) },
            "Fusion:Geck PlayMusic")) {
        spdlog::error("Fusion:Geck PlayMusic hook unavailable; scripted music types that loop play until the next PlayMusic");
    }
    if (!fusionframework::hooks::Install({ ids::TaskQueueInterfaceQueueActorGreetPlayer, reinterpret_cast<void*>(&QueueActorGreetPlayer),
                                             reinterpret_cast<void**>(&originalQueueActorGreetPlayer) },
            "Fusion:Geck force greet retry")) {
        spdlog::error("Fusion:Geck force greet hook unavailable; a converted force greet whose greeting FO4 drops is not asked again");
    }
    if (auto* source = RE::TESTopicInfoEvent::GetEventSource()) source->RegisterSink(&sayToDoneSink);
    if (auto* source = RE::TESPackageEvent::GetEventSource()) source->RegisterSink(&packageSink);
    fusionframework::task::Every(std::chrono::milliseconds(pure::SpokenLine::kTickMs), HasLines, TickLines);
    fusionframework::task::Every(std::chrono::milliseconds(pure::PackageOrder::kTickMs), HasOrders, TickOrders);
    fusionframework::task::Every(std::chrono::milliseconds(pure::QuestStops::kTickMs), HasQuestStops, TickQuestStops);
    fusionframework::task::Every(std::chrono::milliseconds(pure::OwedTalk::kTickMs), HasTalks, TickTalks);
    fusionframework::task::Every(std::chrono::seconds(1), [] { return true; }, LogGreetGates);
    fusionframework::task::Every(std::chrono::milliseconds(pure::ForceGreetRetry::kTickMs), [] { return anyGreets.load(); }, TickGreets);
    if (settingspage::FrameworkLoaded()) fusionframework::player::OnUpdate(100, &FinishObjectLines);
    else spdlog::warn("FusionFramework.dll not loaded; Fusion:Geck intercom lines never end");
    if (auto* ui = RE::UI::GetSingleton()) ui->RegisterSink<RE::MenuOpenCloseEvent>(&dialogueControlsSink);
}

void Revert()
{
    controls = {};
    controlWriters = {};
    if (layer) ApplyControls();
    {
        const std::scoped_lock guard(stateLock);
        challenges.clear();
        inChargen = false;
    }
    {
        const std::scoped_lock guard(questDelayLock);
        questDelays.clear();
    }
    {
        const std::scoped_lock guard(questStopsLock);
        questStops = {};
    }
    {
        const std::scoped_lock guard(talksLock);
        for (const auto& [speaker, talk] : talks) SetGate(talk.gate, false);
        talks.clear();
    }
    {
        const std::scoped_lock guard(sayToDoneLock);
        sayToDone.clear();
    }
    {
        const std::scoped_lock guard(scriptPackagesLock);
        scriptPackages.clear();
        while (!heldPackages.empty()) ReleasePackage(*heldPackages.begin());
    }
    {
        const std::scoped_lock guard(linesLock);
        lines.clear();
        conversation = {};
    }
    ShowConversation(false);
    {
        const std::scoped_lock guard(ordersLock);
        orders.clear();
    }
    conversationPartners.clear();
    unsaidReplies.clear();
    objectLines.clear();
    speakingObjects.clear();
    ReleaseTalkers();
    {
        const std::scoped_lock guard(greetsLock);
        greets.clear();
        plainGreets.clear();
        anyGreets = false;
    }
    {
        const std::scoped_lock guard(dispositionLock);
        dispositions.clear();
    }
    {
        const std::scoped_lock guard(questObjectLock);
        questObjects.clear();
        anyQuestObject = false;
    }
    {
        const std::scoped_lock guard(fatigueLock);
        fatigues.clear();
        anyFatigue = false;
    }
    if (noActivationSound) ClearNoActivationSound({});
    // As TESAudio::ScriptedMusicState::Revert takes its own types off the music stack.
    if (auto* music = scriptedMusic.exchange(nullptr)) PostMusic(music, MusicMessage::kRemoveImmediate);
    const std::scoped_lock guard(ignoreCrimeLock);
    ignoreCrime.clear();
}

void Save(const F4SE::SerializationInterface* a_serialization)
{
    if ((controls.disabledUserEvents || controls.fastTravelDisabled) &&
        !a_serialization->WriteRecord(kControlsRecord, kRecordVersion, &controls, sizeof(controls))) {
        spdlog::error("Fusion:Geck: player controls co-save write failed");
    }
    {
        const std::scoped_lock guard(stateLock);
        if (inChargen && !a_serialization->WriteRecord(kChargenRecord, kRecordVersion, &inChargen, sizeof(inChargen))) {
            spdlog::error("Fusion:Geck: chargen co-save write failed");
        }
        WriteIds(a_serialization, kChallengeRecord, pure::EncodeChallenges(challenges), "challenge");
    }
    {
        const std::scoped_lock guard(questDelayLock);
        WriteIds(a_serialization, kQuestDelayRecord, std::vector<std::pair<RE::TESFormID, float>>(questDelays.begin(), questDelays.end()), "quest delay");
    }
    {
        const std::scoped_lock guard(sayToDoneLock);
        WriteIds(a_serialization, kSayToDoneRecord, pure::EncodeNamedIds(sayToDone), "SayToDone");
    }
    {
        const std::scoped_lock guard(linesLock);
        std::vector<LineEntry> entries;
        for (const auto& [speaker, line] : lines) {
            if (line.state != pure::SpokenLine::State::kIdle) entries.push_back({ speaker, line.topic, line.listener, line.info, line.state });
        }
        WriteIds(a_serialization, kLineRecord, entries, "line");
    }
    {
        const std::scoped_lock guard(dispositionLock);
        std::vector<DispositionEntry> entries;
        for (const auto& [pair, value] : dispositions) entries.push_back({ pair.first, pair.second, value });
        WriteIds(a_serialization, kDispositionRecord, entries, "disposition");
    }
    {
        const std::scoped_lock guard(questObjectLock);
        WriteIds(a_serialization, kQuestObjectRecord, std::vector<RE::TESFormID>(questObjects.begin(), questObjects.end()), "quest object");
    }
    {
        const std::scoped_lock guard(fatigueLock);
        std::vector<FatigueEntry> entries;
        for (const auto& [actor, fatigue] : fatigues) entries.push_back({ actor, fatigue });
        WriteIds(a_serialization, kFatigueRecord, entries, "fatigue");
    }
    if (noActivationSound) WriteIds(a_serialization, kNoActivationSoundRecord, std::vector<RE::TESFormID>{ noActivationSound }, "activation sound");
    {
        const std::scoped_lock guard(talksLock);
        std::vector<TalkEntry> entries;
        for (const auto& [speaker, talk] : talks) entries.push_back({ speaker, talk.gate });
        WriteIds(a_serialization, kTalkRecord, entries, "owed conversation");
    }
    const std::scoped_lock guard(ignoreCrimeLock);
    WriteIds(a_serialization, kIgnoreCrimeRecord, std::vector<RE::TESFormID>(ignoreCrime.begin(), ignoreCrime.end()), "ignore-crime");
}

bool LoadRecord(const F4SE::SerializationInterface* a_serialization, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length)
{
    switch (a_type) {
    case kChargenRecord: {
        bool loaded{};
        if (a_version == kRecordVersion && a_length == sizeof(loaded) && a_serialization->ReadRecordData(&loaded, sizeof(loaded)) == sizeof(loaded)) {
            const std::scoped_lock guard(stateLock);
            inChargen = loaded;
        }
        return true;
    }
    case kChallengeRecord: {
        const auto bytes = ReadArray<std::byte>(a_serialization, a_version, a_length, "challenge");
        const std::scoped_lock guard(stateLock);
        if (bytes && !pure::DecodeChallenges(*bytes, challenges)) spdlog::error("Fusion:Geck: challenge record truncated");
        return true;
    }
    case kControlsRecord: {
        Controls loaded{};
        if (a_version != kRecordVersion || a_length != sizeof(loaded) || a_serialization->ReadRecordData(&loaded, sizeof(loaded)) != sizeof(loaded)) {
            spdlog::error("Fusion:Geck: player controls record v{} ({} bytes) unreadable", a_version, a_length);
            return true;
        }
        controls = loaded;
        controls.disabledUserEvents &= kManagedUserEvents;
        ApplyControls();
        return true;
    }
    case kQuestDelayRecord: {
        const auto delays = ReadArray<std::pair<RE::TESFormID, float>>(a_serialization, a_version, a_length, "quest delay");
        const std::scoped_lock guard(questDelayLock);
        for (const auto& [saved, delay] : delays.value_or(std::vector<std::pair<RE::TESFormID, float>>{})) {
            if (const auto resolved = a_serialization->ResolveFormID(saved)) questDelays[*resolved] = delay;
        }
        return true;
    }
    case kSayToDoneRecord: {
        const auto bytes = ReadArray<std::byte>(a_serialization, a_version, a_length, "SayToDone");
        const std::scoped_lock guard(sayToDoneLock);
        const auto add = [&](std::uint32_t saved, std::string script) {
            if (const auto resolved = a_serialization->ResolveFormID(saved)) sayToDone[*resolved] = std::move(script);
        };
        if (bytes && !pure::DecodeNamedIds(*bytes, add)) spdlog::error("Fusion:Geck: SayToDone record truncated");
        return true;
    }
    case kLineRecord: {
        const auto entries = ReadArray<LineEntry>(a_serialization, a_version, a_length, "line");
        const std::scoped_lock guard(linesLock);
        for (const auto& entry : entries.value_or(std::vector<LineEntry>{})) {
            const auto resolve = [&](RE::TESFormID saved) { return saved ? a_serialization->ResolveFormID(saved).value_or(0) : 0; };
            const auto speaker = resolve(entry.speaker), topic = resolve(entry.topic);
            if (!speaker || !topic) continue;
            auto& line = lines[speaker];
            line.topic = topic;
            line.listener = resolve(entry.listener);
            line.info = resolve(entry.info);
            line.state = entry.state;
        }
        return true;
    }
    case kDispositionRecord: {
        const auto entries = ReadArray<DispositionEntry>(a_serialization, a_version, a_length, "disposition");
        const std::scoped_lock guard(dispositionLock);
        for (const auto& entry : entries.value_or(std::vector<DispositionEntry>{})) {
            const auto actor = a_serialization->ResolveFormID(entry.actor);
            const auto target = a_serialization->ResolveFormID(entry.target);
            if (actor && target) dispositions[{ *actor, *target }] = entry.value;
        }
        return true;
    }
    case kQuestObjectRecord: {
        const auto formIds = ReadArray<RE::TESFormID>(a_serialization, a_version, a_length, "quest object");
        const std::scoped_lock guard(questObjectLock);
        for (const auto saved : formIds.value_or(std::vector<RE::TESFormID>{})) {
            if (const auto resolved = a_serialization->ResolveFormID(saved)) questObjects.insert(*resolved);
        }
        anyQuestObject = !questObjects.empty();
        return true;
    }
    case kFatigueRecord: {
        const auto entries = ReadArray<FatigueEntry>(a_serialization, a_version, a_length, "fatigue");
        const std::scoped_lock guard(fatigueLock);
        for (const auto& entry : entries.value_or(std::vector<FatigueEntry>{})) {
            if (const auto resolved = a_serialization->ResolveFormID(entry.actor)) fatigues[*resolved] = entry.fatigue;
        }
        anyFatigue = !fatigues.empty();
        return true;
    }
    case kNoActivationSoundRecord: {
        const auto formIds = ReadArray<RE::TESFormID>(a_serialization, a_version, a_length, "activation sound");
        if (formIds && formIds->size() == 1) {
            if (const auto resolved = a_serialization->ResolveFormID(formIds->front())) {
                noActivationSound = *resolved;
                ApplyNoActivationSound();
            }
        }
        return true;
    }
    case kTalkRecord: {
        const auto entries = ReadArray<TalkEntry>(a_serialization, a_version, a_length, "owed conversation");
        const std::scoped_lock guard(talksLock);
        for (const auto& entry : entries.value_or(std::vector<TalkEntry>{})) {
            const auto speaker = a_serialization->ResolveFormID(entry.speaker);
            const auto gate = entry.gate ? a_serialization->ResolveFormID(entry.gate).value_or(0) : 0;
            if (!speaker) continue;
            talks[*speaker] = { .gate = gate };
            SetGate(gate, true);
        }
        return true;
    }
    case kIgnoreCrimeRecord: {
        const auto formIds = ReadArray<RE::TESFormID>(a_serialization, a_version, a_length, "ignore-crime");
        const std::scoped_lock guard(ignoreCrimeLock);
        for (const auto saved : formIds.value_or(std::vector<RE::TESFormID>{})) {
            if (const auto resolved = a_serialization->ResolveFormID(saved)) ignoreCrime.insert(*resolved);
        }
        return true;
    }
    default:
        return false;
    }
}

}

void Load()
{
    const auto* papyrus = F4SE::GetPapyrusInterface();
    if (!papyrus || !papyrus->Register(Register)) spdlog::error("Papyrus registration failed; Fusion:Geck natives unavailable");
    fusionframework::cosave::Add({ Save, LoadRecord, Revert });
}

// A save keeps a created package without its procedure tree. One made by an older version is the package nothing runs.
void RestoreWeaponUses()
{
    const auto* lists = RE::ProcessLists::GetSingleton();
    const auto* source = UseWeaponTemplate();
    if (!lists || !source) return;
    for (const auto* handles : { &lists->highActorHandles, &lists->middleHighActorHandles, &lists->middleLowActorHandles, &lists->lowActorHandles })
        for (const auto& handle : *handles) {
            const auto actor = handle.get();
            auto* process = actor && actor->currentProcess ? actor->currentProcess->middleHigh : nullptr;
            auto* package = process ? process->runOncePackage.package : nullptr;
            if (!package || !package->IsCreated() || !package->packData) continue;
            if (package->data.packType == kCustomPackage) {
                auto* data = reinterpret_cast<CustomPackageData*>(package->packData);
                if (!data->procedureTree) UseTemplateTree(data, source);
            } else if (package->data.packType == kLegacyUseWeaponPackage && package->packTarg) {
                const auto* old = reinterpret_cast<const LegacyUseWeaponData*>(package->packData);
                const auto* object = reinterpret_cast<const std::byte*>(package->packTarg);
                auto* form = object[0] == std::byte{ 1 } ? *reinterpret_cast<RE::TESForm* const*>(object + 8) : nullptr;
                auto* weapon = form ? form->As<RE::TESObjectWEAP>() : nullptr;
                if (!weapon) continue;
                spdlog::info("Fusion:Geck: {:08X} was left in a UseWeapon package that never fired; it runs again", actor->GetFormID());
                RunUseWeapon(actor.get(), { weapon, ReferenceAt(reinterpret_cast<const std::byte*>(package->packLoc), 0x08, 0x18),
                                              ReferenceAt(old->target, 0x00, 0x08), old->shots, old->crouch, old->holdFire, old->alwaysHit, old->doNoDamage });
            }
        }
}

void OnGameDataReady()
{
    Install();
}

float QuestDelay(RE::TESQuest* a_quest, float a_fallback) { return GetQuestDelay({}, a_quest, a_fallback); }

float EvalCondition(RE::TESObjectREFR* a_subject, const RE::BSFixedString& a_function) { return Condition(a_subject, a_function, nullptr, nullptr); }

void Reevaluate(RE::Actor* a_actor) { EvaluatePackageNow(a_actor); }

bool InConversation(const RE::Actor* a_actor)
{
    if (!anyTalkers) return false;
    const std::scoped_lock guard(talkersLock);
    return talkers.contains(a_actor->GetFormID());
}
}

extern "C" __declspec(dllexport) void FusionPapyrus_SetTagSkillProvider(
    bool (*a_isTagged)(const RE::ActorValueInfo*), void (*a_setTagged)(const RE::ActorValueInfo*, bool))
{
    fusionpapyrus::geck::tagSkillIsTagged = a_isTagged;
    fusionpapyrus::geck::tagSkillSetTagged = a_setTagged;
    spdlog::info("Fusion:Geck: tag skills provided");
}
