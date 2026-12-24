#pragma once

// Host-testable parts of the xNVSE / JIP LN event handlers (src/NVSEEvents.cpp, src/JIPEvents.cpp): the handler
// registry, filters, game-load answers and FNV control codes.
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace fusionpapyrus::nvse::events::pure {

inline std::string Lower(std::string_view a_text)
{
    std::string lower(a_text);
    std::ranges::transform(lower, lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return lower;
}

// One registration: the event (lower case), the converted UDF script, and FormID filters (0 matches anything).
struct Handler
{
    std::string event;
    std::string udf;
    std::array<std::uint32_t, 3> filters{};
    int callDelay = 1;  // SetGameMainLoopCallback: frames between calls
    int modeFlag = 0;   // SetGameMainLoopCallback: 1 also in menus
    int framesLeft = 0;
};

inline bool SameRegistration(const Handler& a, const Handler& b)
{
    return a.event == b.event && Lower(a.udf) == Lower(b.udf) && a.filters == b.filters;
}

// A second identical registration replaces the first (its delay/mode), as xNVSE and JIP keep one per UDF and filters.
inline bool Add(std::vector<Handler>& a_handlers, Handler a_handler)
{
    a_handler.event = Lower(a_handler.event);
    const auto found = std::ranges::find_if(a_handlers, [&](const Handler& h) { return SameRegistration(h, a_handler); });
    if (found != a_handlers.end()) {
        found->callDelay = a_handler.callDelay;
        found->modeFlag = a_handler.modeFlag;
        return false;
    }
    a_handlers.push_back(std::move(a_handler));
    return true;
}

// Removes a_udf's handlers of a_event; filters given (non-zero) remove only the registrations with those filters.
inline bool Remove(std::vector<Handler>& a_handlers, std::string_view a_event, std::string_view a_udf, const std::array<std::uint32_t, 3>& a_filters = {})
{
    const auto event = Lower(a_event);
    const auto udf = Lower(a_udf);
    const auto erased = std::erase_if(a_handlers, [&](const Handler& h) {
        if (h.event != event || Lower(h.udf) != udf) return false;
        for (std::size_t i = 0; i < a_filters.size(); ++i)
            if (a_filters[i] && h.filters[i] != a_filters[i]) return false;
        return true;
    });
    return erased > 0;
}

inline bool Matches(const Handler& a_handler, const std::array<std::uint32_t, 3>& a_args)
{
    for (std::size_t i = 0; i < a_args.size(); ++i)
        if (a_handler.filters[i] && a_handler.filters[i] != a_args[i]) return false;
    return true;
}

// The UDF scripts of a_event's handlers whose filters accept a_args.
inline std::vector<std::string> Targets(const std::vector<Handler>& a_handlers, std::string_view a_event, const std::array<std::uint32_t, 3>& a_args = {})
{
    std::vector<std::string> udfs;
    const auto event = Lower(a_event);
    for (const auto& h : a_handlers)
        if (h.event == event && Matches(h, a_args)) udfs.push_back(h.udf);
    return udfs;
}

// GetGameLoaded / GetGameRestarted: true the first time a script asks since the set was last cleared.
inline bool FirstAsk(std::set<std::string>& a_asked, std::string_view a_script)
{
    return a_asked.insert(Lower(a_script)).second;
}

// SetGameMainLoopCallback: the callbacks due this frame (each counts down its delay, then restarts it).
inline std::vector<std::string> DueCallbacks(std::vector<Handler>& a_callbacks, bool a_inMenu)
{
    std::vector<std::string> due;
    for (auto& h : a_callbacks) {
        if (a_inMenu && h.modeFlag == 0) continue;
        if (--h.framesLeft > 0) continue;
        h.framesLeft = std::max(h.callDelay, 1);
        due.push_back(h.udf);
    }
    return due;
}

// The events (lower case) with a registration, and the graph tags behind the play-group / anim-action ones: a copy the
// hot paths read without the registry lock, so an event nobody listens to costs no lock and no allocation.
struct Subscriptions
{
    using Names = std::set<std::string, std::less<>>;
    Names events;
    Names graphTags;
};

// a_text lower-cased on the stack and looked up; text too long for the buffer answers true (the caller's slow path decides).
inline bool ContainsLower(const Subscriptions::Names& a_names, std::string_view a_text)
{
    char lower[96];
    if (a_text.size() > sizeof lower) return true;
    for (std::size_t i = 0; i < a_text.size(); ++i) lower[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(a_text[i])));
    return a_names.contains(std::string_view(lower, a_text.size()));
}

inline Subscriptions Subscribe(const std::vector<Handler>& a_handlers, bool a_anyMainLoop, std::string_view a_playGroupPrefix, std::string_view a_animActionPrefix)
{
    Subscriptions subs;
    if (a_anyMainLoop) subs.events.emplace("mainloop");
    for (const auto& h : a_handlers) {
        subs.events.insert(h.event);
        for (const auto prefix : { a_playGroupPrefix, a_animActionPrefix })
            if (h.event.starts_with(prefix)) subs.graphTags.emplace(h.event.substr(prefix.size()));
    }
    return subs;
}

// FNV control codes (GetControl / OnControlDown) -> the Fallout 4 user event of the same control.
inline constexpr std::array<std::string_view, 28> kFnvControls{
    "Forward", "Back", "StrafeLeft", "StrafeRight", "PrimaryAttack", "Activate", "SecondaryAttack", "Reload",
    "Sneak", "Sprint", "ToggleAlwaysRun", "AutoMove", "Jump", "TogglePOV", "Pipboy", "Wait", "VATS",
    "Hotkey1", "Hotkey2", "Hotkey3", "Hotkey4", "Hotkey5", "Hotkey6", "Hotkey7", "Hotkey8", "Quicksave", "Quickload", "Grab"
};

inline std::optional<int> FnvControlCode(std::string_view a_fo4UserEvent)
{
    for (std::size_t i = 0; i < kFnvControls.size(); ++i)
        if (Lower(kFnvControls[i]) == Lower(a_fo4UserEvent)) return static_cast<int>(i);
    return std::nullopt;
}

// JIP SetOnKeyDownEventHandler's key codes are DirectInput's: keyboard scan codes as Fallout 4 reports them, mouse
// buttons 256 + button (264 / 265 the wheel, which Fallout 4 reports as mouse buttons 8 and 9).
inline std::optional<int> FnvKeyCode(bool a_mouse, std::int32_t a_idCode)
{
    if (a_idCode < 0) return std::nullopt;
    if (a_mouse) return a_idCode < 10 ? std::optional<int>(256 + a_idCode) : std::nullopt;
    return a_idCode < 256 ? std::optional<int>(a_idCode) : std::nullopt;
}

// JIP SetOnMenuOpen/CloseEventHandler menu codes -> the Fallout 4 menu showing the same screen. The Pip-Boy's
// inventory, stats and map pages (1002, 1003, 1023) are all PipboyMenu; codes with no Fallout 4 menu are absent.
inline constexpr std::array<std::pair<int, std::string_view>, 17> kFnvMenus{ {
    { 1001, "MessageBoxMenu" }, { 1002, "PipboyMenu" }, { 1003, "PipboyMenu" }, { 1004, "HUDMenu" },
    { 1007, "LoadingMenu" }, { 1008, "ContainerMenu" }, { 1009, "DialogueMenu" }, { 1012, "SleepWaitMenu" },
    { 1013, "PauseMenu" }, { 1014, "LockpickingMenu" }, { 1023, "PipboyMenu" }, { 1027, "LevelUpMenu" },
    { 1036, "LooksMenu" }, { 1053, "BarterMenu" }, { 1056, "VATSMenu" }, { 1057, "TerminalMenu" }, { 1068, "CookingMenu" },
} };

inline std::vector<int> FnvMenuCodes(std::string_view a_fo4Menu)
{
    std::vector<int> codes;
    for (const auto& [code, menu] : kFnvMenus)
        if (Lower(menu) == Lower(a_fo4Menu)) codes.push_back(code);
    return codes;
}

// JIP SetOnPlayGroupEventHandler: the Fallout 4 animation graph event an FNV animation group's start matches
// (FO4's jump events are JumpUp, JumpFall, JumpDown; weapon draw/sheathe have their own handlers).
inline std::optional<std::string_view> FnvGroupTag(std::string_view a_group)
{
    const auto group = Lower(a_group);
    if (group == "equip") return "weaponDraw";
    if (group == "unequip") return "weaponSheathe";
    if (group.starts_with("jumpstart")) return "JumpUp";
    if (group.starts_with("jumploop")) return "JumpFall";
    if (group.starts_with("jumpland")) return "JumpDown";
    return std::nullopt;
}

// JohnnyGuitar SetJohnnyOnRenderUpdateEventHandler's optional flags: 1 skips menus, 2 skips game mode (4, its pre-render
// variant, still runs in game mode).
inline bool RenderUpdateRuns(int a_flags, bool a_inMenu)
{
    return (a_flags & (a_inMenu ? 1 : 2)) == 0;
}

// Not a graph event: AIProcess::SetupSpecialIdle raises it (FNV anim action 13, Wait_For_Special_Idle).
inline constexpr std::string_view kSpecialIdleTag = "b21:specialidle";

// JIP SetOnAnimActionEventHandler: the Fallout 4 animation graph events that mark FNV anim action a_action (FNV's
// AnimAction enum). Only events the vanilla human graphs raise (state notify events, clip triggers, clip annotations)
// reach the graph event sink; blockStart, reloadStart, staggerStart, recoil and the dodge events are only sent into the
// graph. Empty where Fallout 4 raises nothing at the action's start: 4 Attack_Follow_Through, 6 Attack_Throw_Attach,
// 8 Recoil and 10 Stagger and 11 Dodge (only their end events are raised), 12, 14 and 15-17.
inline std::vector<std::string_view> FnvAnimActionTags(int a_action)
{
    switch (a_action) {
    case 0: return { "weaponDraw" };
    case 1: return { "weaponSheathe" };
    case 2: return { "weaponFire", "weaponSwing" };
    case 3: return { "EjectShellCasing" };
    case 5: return { "throwStartSlave", "mineThrowStartSlave" };
    case 7: return { "blockWinStart" };
    case 9: return { "reloadStateEnter" };
    case 13: return { kSpecialIdleTag };
    default: return {};
    }
}

// JIP SetOnCrippledLimbEventHandler: a limb condition reaching 0 (FNV limb order: head, torso, left arm, right arm,
// left leg, right leg, brain).
inline bool LimbCrippled(float a_before, float a_now)
{
    return a_before > 0.0F && a_now <= 0.0F;
}

// A registration's form filter (0: any) against a form or the forms of the FormList the filter names.
inline bool FilterAccepts(std::uint32_t a_filter, std::uint32_t a_form, const std::vector<std::uint32_t>& a_listForms = {})
{
    return a_filter == 0 || a_filter == a_form || std::ranges::find(a_listForms, a_form) != a_listForms.end();
}

// `Class.Function` (a handler lambda the porting tool generated) or a UDF script, whose function is Call.
inline std::pair<std::string, std::string> SplitHandler(std::string_view a_udf)
{
    const auto dot = a_udf.find('.');
    if (dot == std::string_view::npos) return { std::string(a_udf), "Call" };
    return { std::string(a_udf.substr(0, dot)), std::string(a_udf.substr(dot + 1)) };
}

}
