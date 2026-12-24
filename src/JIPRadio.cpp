#include "pch.h"

#include "GameIDs.h"
#include "JIP.h"
#include "JIPRadio.h"
#include "JIPRadioPure.h"
#include "Store.h"

#include <mutex>
#include <unordered_map>

// JIP LN's activator radio station commands. FO4 keeps a radio's frequency in the RADR table (per base form) and each
// loaded receiver's in RadioManager (per reference); a station is the frequency its transmitter broadcasts on, which
// the porting tool also writes into the station TACT's RADR.
namespace fusionpapyrus::jip::radio {
namespace {
using Global = std::monostate;
using ReceiverData = RE::TESObjectACTIDefs::RadioReceiverData;
using ReceiverTable = RE::BSTHashMap<std::uint32_t, ReceiverData*>;
static_assert(sizeof(ReceiverTable) == 0x30);

constexpr std::string_view kStoreMod = "JIP:Radio";
constexpr std::string_view kStationKey = "Station";

ReceiverData* DataOf(const RE::TESForm* a_form)
{
    static REL::Relocation<std::uintptr_t> plus8{ ids::ActivatorReceiverDataPlus8 };
    if (!a_form) return nullptr;
    const auto& table = *reinterpret_cast<const ReceiverTable*>(plus8.address() - 8);
    const auto it = table.find(a_form->GetFormID());
    return it != table.end() ? it->second : nullptr;
}

// JIP's activator argument: a base form, or a reference for its base.
RE::TESForm* ActivatorOf(RE::TESForm* a_form)
{
    if (auto* ref = a_form ? a_form->As<RE::TESObjectREFR>() : nullptr) a_form = ref->GetObjectReference();
    return a_form && a_form->Is(RE::ENUM_FORM_ID::kACTI) ? a_form : nullptr;
}

std::mutex editLock;
std::unordered_map<std::uint32_t, float> originalFrequencies;  // activator -> its plugin frequency

// Loaded references retune first: TESObjectREFR::SetReceiverFrequency only retunes when the new frequency differs from
// the ref's current one, which is the base's unless the ref has its own (ExtraRadioReceiver, saved with the ref).
void Tune(RE::TESForm& a_activator, ReceiverData& a_data, float a_frequency)
{
    static REL::Relocation<bool (*)(RE::TESObjectREFR*, float)> setReceiverFrequency{ ids::TESObjectREFRSetReceiverFrequency };
    if (auto* tes = RE::TES::GetSingleton()) {
        std::vector<RE::NiPointer<RE::TESObjectREFR>> radios;
        tes->ForEachReference([&](RE::TESObjectREFR* a_ref) {
            if (a_ref && a_ref->GetObjectReference() == &a_activator) radios.emplace_back(a_ref);
            return RE::BSContainer::ForEachResult::kContinue;
        });
        for (const auto& ref : radios) setReceiverFrequency(ref.get(), a_frequency);
    }
    std::scoped_lock guard(editLock);
    originalFrequencies.try_emplace(a_activator.GetFormID(), a_data.frequency);
    a_data.frequency = a_frequency;
}

void SetActivatorRadioStation(Global, RE::TESForm* a_station, RE::TESForm* a_activator)
{
    auto* activator = ActivatorOf(a_activator);
    auto* data = DataOf(activator);
    const auto* station = a_station && a_station->Is(RE::ENUM_FORM_ID::kTACT) ? DataOf(a_station) : nullptr;
    if (!data || !station) return;
    Tune(*activator, *data, station->frequency);
    store::Get().Set({ kStoreMod, activator->GetFormID() }, kStationKey, store::FormRef{ a_station->GetFormID() });
}

RE::TESForm* GetActivatorRadioStation(Global, RE::TESForm* a_activator)
{
    auto* activator = ActivatorOf(a_activator);
    const auto* data = DataOf(activator);
    if (!data) return nullptr;
    std::vector<pure::Station> stations;
    if (auto* handler = RE::TESDataHandler::GetSingleton()) {
        for (auto* tact : handler->GetFormArray<RE::BGSTalkingActivator>())
            if (const auto* radr = DataOf(tact)) stations.push_back({ tact->GetFormID(), radr->frequency });
    }
    const auto id = pure::StationOn(data->frequency, stations);
    return id ? RE::TESForm::GetFormByID(id) : nullptr;
}
}

void ReapplyStations()
{
    {
        std::scoped_lock guard(editLock);
        for (const auto& [id, frequency] : originalFrequencies)
            if (auto* data = DataOf(RE::TESForm::GetFormByID(id))) data->frequency = frequency;
        originalFrequencies.clear();
    }
    auto& saved = store::Get();
    for (const auto owner : saved.Owners(kStoreMod, false)) {
        const auto value = owner ? saved.Get({ kStoreMod, owner }, kStationKey) : std::nullopt;
        const auto* station = value ? std::get_if<store::FormRef>(&*value) : nullptr;
        auto* activator = ActivatorOf(RE::TESForm::GetFormByID(owner));
        auto* data = DataOf(activator);
        const auto* tuned = station ? DataOf(RE::TESForm::GetFormByID(station->id)) : nullptr;
        if (data && tuned) Tune(*activator, *data, tuned->frequency);
    }
}

std::vector<std::uint32_t> LoadedRadioRefs()
{
    std::vector<std::uint32_t> found;
    if (auto* tes = RE::TES::GetSingleton()) {
        tes->ForEachReference([&](RE::TESObjectREFR* a_ref) {
            if (a_ref && DataOf(a_ref->GetObjectReference())) found.push_back(a_ref->GetFormID());
            return RE::BSContainer::ForEachResult::kContinue;
        });
    }
    return found;
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    a_vm->BindNativeMethod(kScript, "SetActivatorRadioStation", SetActivatorRadioStation);
    a_vm->BindNativeMethod(kScript, "GetActivatorRadioStation", GetActivatorRadioStation);
    return true;
}
}
