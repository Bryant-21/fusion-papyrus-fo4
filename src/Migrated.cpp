#include "pch.h"

#include "Migrated.h"

#include "fusionframework/AlternateStart.h"

// General-purpose natives: Fusion:Form and Fusion:UI.
namespace fusionpapyrus::migrated {
namespace {
using Global = std::monostate;
using fusionframework::alternatestart::SameName;

constexpr auto kForm = "Fusion:Form";
constexpr auto kUI = "Fusion:UI";
// This only absorbs float rounding.
constexpr float kDoorRadius = 64.0F;

bool FromPlugin(const RE::TESForm& form, std::string_view plugin)
{
    const auto* file = form.GetFile(0);
    return file && SameName(file->GetFilename(), plugin);
}

// Quests are found by EditorID, which FO4 keeps on TESQuest at runtime. Several quests of a merged plugin can share
// one: the richest wins. Returned as Form:
// TESQuest has no safe packer.
RE::TESForm* FindQuest(Global, std::string plugin, std::string editorID)
{
    auto* data = RE::TESDataHandler::GetSingleton();
    if (!data) return nullptr;
    std::vector<RE::TESQuest*> quests;
    std::vector<fusionframework::alternatestart::QuestContent> contents;
    for (auto* quest : data->GetFormArray<RE::TESQuest>()) {
        if (quest && FromPlugin(*quest, plugin) && SameName(quest->GetFormEditorID(), editorID)) {
            quests.push_back(quest);
            contents.push_back({ quest->stages.size(), quest->objectives.size(), quest->aliases.size() });
        }
    }
    const auto index = fusionframework::alternatestart::RichestQuest(contents);
    if (!index) {
        spdlog::warn("FindQuest: quest {} not in {}", editorID, plugin);
        return nullptr;
    }
    if (quests.size() > 1)
        spdlog::info("FindQuest: {} quests named {} in {}; using {:08X} ({} stages)", quests.size(), editorID, plugin,
                     quests[*index]->GetFormID(), contents[*index].stages);
    return quests[*index];
}

// Placed refs keep no EditorID at runtime: a load door is the persistent
// teleport ref of the named worldspace standing at its source position.
RE::TESObjectREFR* FindLoadDoor(Global, std::string plugin, std::string worldSpace, float x, float y, float z)
{
    auto* data = RE::TESDataHandler::GetSingleton();
    if (!data) return nullptr;
    for (auto* world : data->GetFormArray<RE::TESWorldSpace>()) {
        if (!world || !world->persistentCell || !FromPlugin(*world, plugin) || !SameName(world->GetFormEditorID(), worldSpace))
            continue;
        std::vector<RE::TESObjectREFR*> doors;
        std::vector<fusionframework::alternatestart::Point> points;
        world->persistentCell->ForEachReferenceInRange({ x, y, z }, kDoorRadius, [&](RE::TESObjectREFR* ref) {
            if (ref->extraList && ref->extraList->HasType<RE::ExtraTeleport>()) {
                doors.push_back(ref);
                points.push_back({ ref->GetPositionX(), ref->GetPositionY(), ref->GetPositionZ() });
            }
            return RE::BSContainer::ForEachResult::kContinue;
        });
        if (const auto index = fusionframework::alternatestart::NearestWithin(points, { x, y, z }, kDoorRadius)) return doors[*index];
        spdlog::warn("FindLoadDoor: no load door at ({}, {}, {}) in {} of {}", x, y, z, worldSpace, plugin);
        return nullptr;
    }
    spdlog::warn("FindLoadDoor: worldspace {} not in {}", worldSpace, plugin);
    return nullptr;
}

std::string GetName(Global, RE::TESForm* form)
{
    return form ? std::string(RE::TESFullName::GetFullName(*form)) : std::string{};
}

// Distinct base forms with a positive count, in inventory order.
std::vector<RE::TESForm*> GetInventoryItems(Global, RE::TESObjectREFR* container)
{
    std::vector<RE::TESForm*> result;
    if (container && container->inventoryList) {
        RE::BSAutoReadLock lock(container->inventoryList->rwLock);
        for (const auto& item : container->inventoryList->data)
            if (item.object && item.GetCount() > 0) result.push_back(item.object);
    }
    return result;
}

// Queued on the UI thread; the caller waits for UI.IsMenuOpen(asMenu) to turn false.
void CloseMenu(Global, std::string menu)
{
    if (auto* tasks = F4SE::GetTaskInterface()) tasks->AddUITask([menu] {
        if (auto* queue = RE::UIMessageQueue::GetSingleton()) queue->AddMessage(menu, RE::UI_MESSAGE_TYPE::kHide);
    });
}
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    a_vm->BindNativeMethod(kForm, "FindQuest", FindQuest);
    a_vm->BindNativeMethod(kForm, "FindLoadDoor", FindLoadDoor);
    a_vm->BindNativeMethod(kForm, "GetName", GetName);
    a_vm->BindNativeMethod(kForm, "GetInventoryItems", GetInventoryItems);
    a_vm->BindNativeMethod(kUI, "CloseMenu", CloseMenu);
    spdlog::info("Fusion:Form / Fusion:UI natives bound");
    return true;
}
}
