#include "pch.h"

#include "GameIDs.h"
#include "Geck.h"
#include "GeckAI.h"
#include "GeckAIPure.h"
#include "Titans.h"

// GECK GetCurrentAIPackage / GetCurrentAIProcedure in FO3 / FNV codes. Bound non-tasklet: they read the actor's AI
// process on the main thread.
namespace fusionpapyrus::geck::ai {
namespace {
using Global = std::monostate;

pure::ActorAI Read(RE::Actor* a_actor, const char* a_condition)
{
    using GetCurrentPackageFn = RE::TESPackage* (*)(RE::Actor*);
    static REL::Relocation<GetCurrentPackageFn> getCurrentPackage{ ids::ActorGetCurrentPackage };
    pure::ActorAI ai{ .engine = EvalCondition(a_actor, a_condition) };
    auto* package = a_actor->currentProcess ? getCurrentPackage(a_actor) : nullptr;
    if (const auto* data = package ? titans::CatalogData(package) : nullptr) ai.sourceType = data->packageType;
    ai.inCombat = a_actor->IsInCombat();
    ai.inConversation = InConversation(a_actor);
    ai.sleeping = a_actor->DoGetSitSleepState() == RE::SIT_SLEEP_STATE::kIsSleeping;
    return ai;
}

std::int32_t GetCurrentAIPackage(Global, RE::TESObjectREFR* a_self)
{
    auto* actor = a_self ? a_self->As<RE::Actor>() : nullptr;
    return actor ? pure::PackageCode(Read(actor, "GetCurrentAIPackage")) : -1;
}

std::int32_t GetCurrentAIProcedure(Global, RE::TESObjectREFR* a_self)
{
    auto* actor = a_self ? a_self->As<RE::Actor>() : nullptr;
    if (!actor) return -1;
    auto ai = Read(actor, "GetCurrentAIProcedure");
    ai.fleeing = EvalCondition(actor, "IsFleeing") != 0.0F;
    return pure::ProcedureCode(ai);
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    a_vm->BindNativeMethod(kScript, "GetCurrentAIPackage", GetCurrentAIPackage, false, false);
    a_vm->BindNativeMethod(kScript, "GetCurrentAIProcedure", GetCurrentAIProcedure, false, false);
    return true;
}
}

void Load()
{
    const auto* papyrus = F4SE::GetPapyrusInterface();
    if (!papyrus || !papyrus->Register(Register)) spdlog::error("Papyrus registration failed; Fusion:Geck AI natives unavailable");
}
}
