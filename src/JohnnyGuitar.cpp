#include "pch.h"

#include "JIPActor2.h"
#include "JIPRadio.h"
#include "JohnnyGuitar.h"
#include "EditorIdCache.h"
#include "JohnnyGuitarPure.h"
#include "NVSE.h"

#include "fusionui/fo4/MenuRefs.h"

#include <random>

namespace fusionpapyrus::johnnyguitar {
namespace {
using Global = std::monostate;
using nvse::pure::ArrayID;
using nvse::pure::ArrayKind;
using nvse::pure::Element;
using nvse::pure::FormRef;

const auto g_loadedAt = GetTickCount64();

std::optional<pure::DdsInfo> TextureInfo(const std::string& a_path)
{
    // shortcut: loose files under Data only; textures inside BA2 archives read as missing. Read them through
    // BSResource streams when a converted mod needs packed textures.
    const auto bytes = pure::ReadFileBytes(pure::GameDirectory() / "Data" / pure::TexturePath(a_path), 128);
    return bytes ? pure::ParseDdsHeader(*bytes) : std::nullopt;
}

std::string Hash(const std::string& a_path, const wchar_t* a_algorithm)
{
    const auto file = pure::GameFile(a_path);
    return file ? pure::HashFile(*file, a_algorithm) : std::string();
}

std::vector<RE::TESForm*> Forms(const nvse::pure::Array& a_array, bool& a_allForms)
{
    std::vector<RE::TESForm*> out;
    a_allForms = true;
    for (const auto& [key, value] : a_array.items) {
        const auto* ref = std::get_if<FormRef>(&value);
        auto* form = ref ? RE::TESForm::GetFormByID(ref->id) : nullptr;
        if (form) {
            out.push_back(form);
        } else {
            a_allForms = false;
        }
    }
    return out;
}

ArrayID NewArray(std::vector<Element> a_values)
{
    ArrayID id = 0;
    nvse::WithArrays([&](nvse::pure::ArrayStore& store) { id = store.FromValues(std::move(a_values)); });
    return id;
}

RE::TESWorldSpace* RootWorldspace(RE::TESWorldSpace* a_world)
{
    while (a_world && a_world->parentWorld) a_world = a_world->parentWorld;
    return a_world;
}

RE::TESWorldSpace* PlayerRootWorldspace()
{
    const auto* player = RE::PlayerCharacter::GetSingleton();
    const auto* cell = player ? player->GetParentCell() : nullptr;
    return cell && !cell->IsInterior() ? RootWorldspace(cell->worldSpace) : nullptr;
}

RE::NiAVObject* Node(RE::TESObjectREFR* a_ref, const std::string& a_name)
{
    auto* root = a_ref ? a_ref->Get3D() : nullptr;
    return root ? root->GetObjectByName(RE::BSFixedString(a_name)) : nullptr;
}

float Distance(const RE::NiPoint3& a, const RE::NiPoint3& b)
{
    const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

const RE::BGSTerminal::MenuItem* MenuItem(const RE::BGSTerminal* a_terminal, std::int32_t a_index)
{
    if (!a_terminal || a_index < 0 || a_index >= static_cast<std::int32_t>(a_terminal->menuItems.size())) return nullptr;
    return &a_terminal->menuItems[a_index];
}

std::string EditorID(const RE::TESForm* a_form) { return fusionpapyrus::edid::Name(a_form); }

std::vector<float> Floats(const std::array<float, 3>& a_values) { return { a_values.begin(), a_values.end() }; }
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    using S = std::string;

    // Forms and files
    vm.BindNativeMethod(kScript, "GetAllGameRadios", +[](Global) -> std::int32_t {
        const auto radios = jip::radio::LoadedRadioRefs();
        return radios.empty() ? 0 : jip::MakeFormsArray(radios);
    });
    vm.BindNativeMethod(kScript, "GetEditorID", +[](Global, RE::TESForm* a_form) { return fusionpapyrus::edid::Name(a_form); });
    vm.BindNativeMethod(kScript, "EditorIDToFormID", +[](Global, S a_editorID) -> RE::TESForm* {
        return fusionpapyrus::edid::Find(a_editorID);
    });
    vm.BindNativeMethod(kScript, "GetFormOverrideIndex", +[](Global, RE::TESForm* a_form) -> std::int32_t {
        if (!a_form) return 0;
        const auto* file = a_form->GetFile(-1);
        return file ? file->GetCompileIndex() : 0xFF;
    });
    vm.BindNativeMethod(kScript, "MD5File", +[](Global, S a_path) { return Hash(a_path, BCRYPT_MD5_ALGORITHM); });
    vm.BindNativeMethod(kScript, "SHA1File", +[](Global, S a_path) { return Hash(a_path, BCRYPT_SHA1_ALGORITHM); });
    vm.BindNativeMethod(kScript, "GetPixelFromBMP", +[](Global, S a_path, std::int32_t a_x, std::int32_t a_y) {
        std::vector<std::int32_t> out;
        const auto file = pure::GameFile(a_path);
        const auto bytes = file ? pure::ReadFileBytes(*file) : std::nullopt;
        if (bytes && a_x >= 0 && a_y >= 0) {
            if (const auto rgb = pure::Bmp24Pixel(*bytes, static_cast<std::uint32_t>(a_x), static_cast<std::uint32_t>(a_y))) out.assign(rgb->begin(), rgb->end());
        }
        return out;
    });
    vm.BindNativeMethod(kScript, "GetTextureWidth", +[](Global, S a_path, bool) { const auto i = TextureInfo(a_path); return i ? static_cast<std::int32_t>(i->width) : 0; });
    vm.BindNativeMethod(kScript, "GetTextureHeight", +[](Global, S a_path) { const auto i = TextureInfo(a_path); return i ? static_cast<std::int32_t>(i->height) : 0; });
    vm.BindNativeMethod(kScript, "GetTextureMipMapCount", +[](Global, S a_path) { const auto i = TextureInfo(a_path); return i ? static_cast<std::int32_t>(i->mipMaps) : 0; });
    vm.BindNativeMethod(kScript, "GetTextureFormat", +[](Global, S a_path) { const auto i = TextureInfo(a_path); return i ? i->format : 0; });

    // Utility
    vm.BindNativeMethod(kScript, "IsDLLLoaded", +[](Global, S a_name, bool a_anyFolder) {
        const auto module = GetModuleHandleA((a_name + ".dll").c_str());
        if (!module) return false;
        if (a_anyFolder) return true;
        wchar_t path[MAX_PATH]{};
        GetModuleFileNameW(module, path, MAX_PATH);
        const auto relative = std::filesystem::path(path).lexically_relative(pure::GameDirectory());
        return !relative.empty() && *relative.begin() != "..";
    });
    vm.BindNativeMethod(kScript, "GetTimePlayed", +[](Global, std::int32_t a_unit) {
        return static_cast<float>(pure::TimePlayed(GetTickCount64() - g_loadedAt, a_unit));
    });
    vm.BindNativeMethod(kScript, "RGBtoHSV", +[](Global, float r, float g, float b) { return Floats(pure::RgbToHsv(r, g, b)); });
    vm.BindNativeMethod(kScript, "HSVtoRGB", +[](Global, float h, float s, float v) { return Floats(pure::HsvToRgb(h, s, v)); });

    // array_var (the Fusion:NVSE store)
    vm.BindNativeMethod(kScript, "ar_Shuffle", +[](Global, ArrayID a_array) {
        std::vector<Element> values;
        nvse::WithArrays([&](nvse::pure::ArrayStore& store) {
            const auto* a = store.Get(a_array);
            if (!a || a->kind != ArrayKind::kArray) return;
            for (const auto& [key, value] : a->items) values.push_back(value);
        });
        std::shuffle(values.begin(), values.end(), std::mt19937{ std::random_device{}() });
        return NewArray(std::move(values));
    });
    vm.BindNativeMethod(kScript, "ar_SortEditor", +[](Global, ArrayID a_array, bool a_reverse) {
        std::vector<RE::TESForm*> forms;
        bool allForms = false;
        nvse::WithArrays([&](nvse::pure::ArrayStore& store) {
            if (const auto* a = store.Get(a_array)) forms = Forms(*a, allForms);
        });
        std::vector<Element> values;
        if (allForms) {
            std::ranges::stable_sort(forms, [&](const RE::TESForm* x, const RE::TESForm* y) {
                const auto c = _stricmp(EditorID(x).c_str(), EditorID(y).c_str());
                return a_reverse ? c > 0 : c < 0;
            });
            for (const auto* form : forms) values.emplace_back(FormRef{ form->GetFormID() });
        }
        return NewArray(std::move(values));
    });
    vm.BindNativeMethod(kScript, "ar_IsFormInList", +[](Global, ArrayID a_array, RE::BGSListForm* a_list, bool a_fullMatch) {
        if (!a_list) return false;
        std::vector<RE::TESForm*> forms;
        bool allForms = false;
        bool exists = false;
        nvse::WithArrays([&](nvse::pure::ArrayStore& store) {
            if (const auto* a = store.Get(a_array)) exists = true, forms = Forms(*a, allForms);
        });
        if (!exists) return false;
        const auto inList = [&](const RE::TESForm* form) { return a_list->ContainsItem(form); };
        return a_fullMatch ? allForms && std::ranges::all_of(forms, inList) : std::ranges::any_of(forms, inList);
    });

    // Gameplay
    vm.BindNativeMethod(kScript, "GetLifeState", +[](Global, RE::Actor* a_actor) { return a_actor ? static_cast<std::int32_t>(a_actor->lifeState) : -1; });
    vm.BindNativeMethod(kScript, "GetQuestFailed", +[](Global, RE::TESQuest* a_quest) {
        return a_quest && (a_quest->data.flags & std::to_underlying(RE::QuestFlag::kFailed)) != 0;
    });
    vm.BindNativeMethod(kScript, "GetPCRootWorldspace", +[](Global) -> RE::TESWorldSpace* { return PlayerRootWorldspace(); });
    vm.BindNativeMethod(kScript, "GetPCInRootWorldspace", +[](Global, RE::TESWorldSpace* a_world) {
        return a_world && a_world == PlayerRootWorldspace();
    });
    vm.BindNativeMethod(kScript, "Get3DDistanceToNiNode", +[](Global, RE::TESObjectREFR* a_ref, S a_node, float x, float y, float z) {
        const auto* node = Node(a_ref, a_node);
        return node ? Distance(node->world.translate, { x, y, z }) : 0.0f;
    });
    vm.BindNativeMethod(kScript, "Get3DDistanceBetweenNiNodes", +[](Global, RE::TESObjectREFR* a_refA, RE::TESObjectREFR* a_refB, S a_nodeA, S a_nodeB) {
        const auto* a = Node(a_refA, a_nodeA);
        const auto* b = Node(a_refB, a_nodeB);
        return a && b ? Distance(a->world.translate, b->world.translate) : 0.0f;
    });

    vm.BindNativeMethod(kScript, "TogglePipBoy", +[](Global, std::int32_t) {
        auto* ui = RE::UI::GetSingleton();
        auto* queue = RE::UIMessageQueue::GetSingleton();
        if (!ui || !queue) return false;
        queue->AddMessage("PipboyMenu", fusionui::fo4::menurefs::IsOpen("PipboyMenu") ? RE::UI_MESSAGE_TYPE::kHide : RE::UI_MESSAGE_TYPE::kShow);
        return true;
    });

    // Form data
    vm.BindNativeMethod(kScript, "GetBaseEffectAV", +[](Global, RE::EffectSetting* a_effect) -> RE::ActorValueInfo* { return a_effect ? a_effect->data.primaryAV : nullptr; });
    vm.BindNativeMethod(kScript, "GetBaseEffectArchetype", +[](Global, RE::EffectSetting* a_effect) {
        return a_effect ? static_cast<std::int32_t>(a_effect->data.archetype.underlying()) : -1;
    });
    vm.BindNativeMethod(kScript, "GetActorEffectType", +[](Global, RE::SpellItem* a_spell) {
        return a_spell ? static_cast<std::int32_t>(a_spell->data.spellType.underlying()) : -1;
    });
    vm.BindNativeMethod(kScript, "GetFactionFlags", +[](Global, RE::TESFaction* a_faction) { return a_faction ? static_cast<std::int32_t>(a_faction->data.flags) : 0; });
    vm.BindNativeMethod(kScript, "SetFactionFlags", +[](Global, RE::TESFaction* a_faction, std::int32_t a_flags) {
        if (a_faction) a_faction->data.flags = static_cast<std::uint32_t>(a_flags);
    });
    vm.BindNativeMethod(kScript, "GetFactionMembers", +[](Global, RE::TESFaction* a_faction, std::int32_t a_rank) {
        std::vector<Element> members;
        auto* data = RE::TESDataHandler::GetSingleton();
        if (a_faction && data) {
            for (auto* npc : data->GetFormArray<RE::TESNPC>()) {
                if (!npc) continue;
                for (const auto& entry : static_cast<RE::TESActorBaseData*>(npc)->factions) {
                    if (entry.faction == a_faction && (a_rank < 0 || entry.rank == a_rank)) {
                        members.emplace_back(FormRef{ npc->GetFormID() });
                        break;
                    }
                }
            }
        }
        return NewArray(std::move(members));
    });
    vm.BindNativeMethod(kScript, "GetNoteType", +[](Global, RE::BGSNote* a_note) { return a_note ? static_cast<std::int32_t>(a_note->type) : -1; });

    // Terminals (menu items by index)
    vm.BindNativeMethod(kScript, "GetTerminalMenuItemCount", +[](Global, RE::BGSTerminal* a_terminal) {
        return a_terminal ? static_cast<std::int32_t>(a_terminal->menuItems.size()) : 0;
    });
    vm.BindNativeMethod(kScript, "GetTerminalMenuItemText", +[](Global, RE::BGSTerminal* a_terminal, std::int32_t a_textType, std::int32_t a_index) {
        const auto* item = MenuItem(a_terminal, a_index);
        if (!item || (a_textType != 1 && a_textType != 2)) return S();
        return S(a_textType == 1 ? item->itemText.QString() : item->responseText.QString());
    });
    vm.BindNativeMethod(kScript, "GetTerminalMenuItemFlags", +[](Global, RE::BGSTerminal* a_terminal, std::int32_t a_index) {
        const auto* item = MenuItem(a_terminal, a_index);
        return item ? static_cast<std::int32_t>(item->flags.underlying()) : 0;
    });
    vm.BindNativeMethod(kScript, "GetTerminalMenuItemSubmenu", +[](Global, RE::BGSTerminal* a_terminal, std::int32_t a_index) -> RE::TESForm* {
        const auto* item = MenuItem(a_terminal, a_index);
        return item && item->flags == RE::BGSTerminal::MenuItem::Flag::kSubmenu ? item->selectionResult.subMenu : nullptr;
    });
    vm.BindNativeMethod(kScript, "GetTerminalMenuItemNote", +[](Global, RE::BGSTerminal* a_terminal, std::int32_t a_index) -> RE::TESForm* {
        const auto* item = MenuItem(a_terminal, a_index);
        return item && item->flags == RE::BGSTerminal::MenuItem::Flag::kHolotape ? item->selectionResult.holotape : nullptr;
    });

    spdlog::info("Fusion:JohnnyGuitar natives bound");
    return true;
}
}
