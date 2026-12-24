#include "pch.h"

#include "JIPUI.h"

#include "B21LegendsSkillsAPI.h"
#include "fusionpapyrus/Providers.h"
#include "fusionui/fo4/MenuRefs.h"

// Fusion:JIP menu commands (IsComponentLoaded, InjectUIXML, SetFontFile, ShowTextInputMenu, ShowLevelUpMenuEx) and
// Fusion:UI.ShowBookMenu (BookMenuRestored), drawn by FusionHUD's FNV menu bridge through the "MenuXml"
// provider. Without FusionHUD they return False and show nothing.
namespace fusionpapyrus::jip::ui {
namespace {
using Global = std::monostate;
using S = std::string;
constexpr auto kScript = "Fusion:JIP";
constexpr auto kUI = "Fusion:UI";

const FusionPapyrus_MenuXml* Bridge()
{
    return providers::Find<FusionPapyrus_MenuXml>(providers::kMenuXml);
}

// The text-input menu's OK: the converted UDF's Global Call(String).
void TextEntered(const char* a_udf, const char* a_text)
{
    const auto* game = RE::GameVM::GetSingleton();
    const auto vm = game ? game->GetVM() : nullptr;
    if (!vm || !a_udf || !*a_udf) return;
    const RE::BSFixedString text(a_text ? a_text : "");
    const RE::BSTThreadScrapFunction<bool(RE::BSScrapArray<RE::BSScript::Variable>&)> arguments{
        [text](RE::BSScrapArray<RE::BSScript::Variable>& out) {
            RE::BSScrapArray<RE::BSScript::Variable> values{ 1 };
            values[0] = text;
            out = std::move(values);
            return true;
        } };
    if (!vm->DispatchStaticCall(RE::BSFixedString(a_udf), "Call", arguments, RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>{}))
        spdlog::warn("ShowTextInputMenu: cannot call {}.Call", a_udf);
}

// Legends' skill points (version 2 of its API); a Legends without the call, or none loaded, grants nothing.
void GrantSkillPoints(std::int32_t a_points)
{
    const auto module = ::GetModuleHandleA("B21_LegendsOfTheWasteland.dll");
    const auto get = module ? reinterpret_cast<B21LOTW_GetSkillsApi_t>(::GetProcAddress(module, "B21LOTW_GetSkillsApi")) : nullptr;
    const auto* api = get ? get() : nullptr;
    if (api && api->version >= 2 && api->size >= sizeof(B21LOTW_SkillsApi)) api->grantSkillPoints(a_points);
}

bool ShowBookMenu(Global, std::int32_t, RE::TESForm* a_book)
{
    auto* book = a_book ? a_book->As<RE::TESObjectBOOK>() : nullptr;
    const auto* bridge = Bridge();
    if (!book || !FUSIONPAPYRUS_PROVIDER_HAS(bridge, showBook)) return false;
    RE::BSString text;
    static_cast<RE::TESDescription*>(book)->GetDescription(text, book);
    return bridge->showBook(text.c_str());
}
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    vm.BindNativeMethod(kScript, "IsComponentLoaded", +[](Global, S a_path) {
        const auto* bridge = Bridge();
        return FUSIONPAPYRUS_PROVIDER_HAS(bridge, isLoaded) && bridge->isLoaded(a_path.c_str());
    });
    vm.BindNativeMethod(kScript, "InjectUIXML", +[](Global, S a_menu, S a_file) {
        const auto* bridge = Bridge();
        return FUSIONPAPYRUS_PROVIDER_HAS(bridge, inject) && bridge->inject(a_menu.c_str(), a_file.c_str());
    });
    vm.BindNativeMethod(kScript, "SetFontFile", +[](Global, std::int32_t a_font, S a_file) {
        const auto* bridge = Bridge();
        return FUSIONPAPYRUS_PROVIDER_HAS(bridge, setFontFile) && bridge->setFontFile(a_font, a_file.c_str());
    });
    vm.BindNativeMethod(kScript, "ShowTextInputMenu", +[](Global, S a_udf, float a_width, float a_height, S a_title) {
        const auto* bridge = Bridge();
        return FUSIONPAPYRUS_PROVIDER_HAS(bridge, showTextInput) &&
               bridge->showTextInput(a_title.c_str(), a_width, a_height, a_udf.c_str(), TextEntered);
    });
    vm.BindNativeMethod(kScript, "ShowLevelUpMenuEx", +[](Global, std::int32_t a_points) {
        GrantSkillPoints(a_points);
        if (const auto* bridge = Bridge(); FUSIONPAPYRUS_PROVIDER_HAS(bridge, showLevelUp)) bridge->showLevelUp(a_points);
    });
    vm.BindNativeMethod(kScript, "ClickMenuTile", +[](Global, S a_path) {
        const auto* bridge = Bridge();
        return FUSIONPAPYRUS_PROVIDER_HAS(bridge, clickTile) && bridge->clickTile(a_path.c_str());
    });
    vm.BindNativeMethod(kScript, "UnloadUIComponent", +[](Global, S a_path) {
        const auto* bridge = Bridge();
        return FUSIONPAPYRUS_PROVIDER_HAS(bridge, unloadTile) && bridge->unloadTile(a_path.c_str());
    });
    vm.BindNativeMethod(kScript, "AddTileFromTemplate", +[](Global, S a_args) {
        // JIP's arguments arrive as one format string: "parent|template|name".
        const auto first = a_args.find('|');
        if (first == S::npos) return false;
        const auto second = a_args.find('|', first + 1);
        const auto parent = a_args.substr(0, first);
        const auto templ = a_args.substr(first + 1, second == S::npos ? S::npos : second - first - 1);
        const auto name = second == S::npos ? S() : a_args.substr(second + 1);
        const auto* bridge = Bridge();
        return FUSIONPAPYRUS_PROVIDER_HAS(bridge, addTileFromTemplate) && bridge->addTileFromTemplate(parent.c_str(), templ.c_str(), name.c_str());
    });
    vm.BindNativeMethod(kScript, "GetMenuTargetRef", +[](Global, std::int32_t a_menu) -> RE::TESObjectREFR* {
        if (a_menu == 1053)
            if (const auto menu = fusionui::fo4::menurefs::Get<RE::BarterMenu>()) return menu->vendorActor.get().get();
        if (a_menu == 1008)
            if (const auto menu = fusionui::fo4::menurefs::Get<RE::ContainerMenu>()) return menu->containerRef.get().get();
        return nullptr;
    });
    vm.BindNativeMethod(kScript, "RefreshItemsList", +[](Global) {
        // The menu's own list rebuild, on the UI thread its movie runs on.
        if (auto* tasks = F4SE::GetTaskInterface()) tasks->AddUITask([] {
            for (const auto* name : { "BarterMenu", "ContainerMenu" }) {
                const auto menu = fusionui::fo4::menurefs::Get(name);
                if (!menu) continue;
                auto& container = static_cast<RE::ContainerMenuBase&>(*menu);
                for (const bool inContainer : { false, true }) {
                    container.UpdateList(inContainer);
                    container.UpdateEncumbranceAndCaps(inContainer, 0);
                }
            }
        });
    });
    vm.BindNativeMethod(kUI, "ShowBookMenu", ShowBookMenu);
    spdlog::info("Fusion:JIP / Fusion:UI menu natives bound");
    return true;
}
}
