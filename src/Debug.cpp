#include "pch.h"

#include "Debug.h"
#include "DebugPure.h"
#include "GameIDs.h"

#include <MinHook.h>
#include <REX/W32/OLE32.h>
#include <REX/W32/SHELL32.h>
#include <spdlog/sinks/rotating_file_sink.h>

#include <atomic>
#include <filesystem>
#include <mutex>
#include <unordered_map>

// CommonLibF4 declares this destructor without defining it; TryCallback below needs one.
RE::BSScript::IStackCallbackFunctor::~IStackCallbackFunctor() = default;

namespace fusionpapyrus::debug {
namespace {
using Global = std::monostate;
using RE::BSScript::ErrorLogger;
using RE::BSScript::IVirtualMachine;
using RE::BSScript::Stack;
using RE::BSScript::StackFrame;
using RE::BSScript::Variable;
using ObjectPtr = RE::BSTSmartPointer<RE::BSScript::Object>;

// ScriptObject parameters arrive as Var: CommonLibF4 has no type info for an object smart pointer parameter.
ObjectPtr AsObject(const Variable* a_value)
{
    return a_value && a_value->is<RE::BSScript::Object>() ? RE::BSScript::get<RE::BSScript::Object>(*a_value) : nullptr;
}
using VM = RE::BSScript::Internal::VirtualMachine;

pure::ErrorStore g_errors;
pure::TimerStore g_timers;
std::atomic_bool g_assertNotification{ true };

// ---- Per-mod logs: My Games/Fallout4/F4SE/Papyrus/<mod>.log ------------------------------------------------

constexpr std::size_t kMaxLogs = 128;
constexpr std::size_t kLogBytes = 5 * 1024 * 1024;
constexpr std::size_t kLogBackups = 3;

std::filesystem::path g_logDir;
std::mutex g_logLock;
std::unordered_map<std::string, std::shared_ptr<spdlog::logger>> g_logs;

std::filesystem::path LogDirectory()
{
    wchar_t* documents = nullptr;
    const auto result = REX::W32::SHGetKnownFolderPath(REX::W32::FOLDERID_Documents, REX::W32::KF_FLAG_DEFAULT, nullptr, &documents);
    std::filesystem::path path = result == 0 && documents ? documents : L"";
    if (documents) REX::W32::CoTaskMemFree(documents);
    if (path.empty()) return {};
    return path / "My Games" / F4SE::GetSaveFolderName() / "F4SE" / "Papyrus";
}

std::shared_ptr<spdlog::logger> ModLogger(std::string_view a_mod)
{
    auto name = pure::LogFileName(a_mod);
    std::scoped_lock lock(g_logLock);
    if (g_logs.size() >= kMaxLogs && !g_logs.contains(name)) name = "Papyrus";
    if (const auto it = g_logs.find(name); it != g_logs.end()) return it->second;
    if (g_logDir.empty()) return nullptr;
    try {
        std::filesystem::create_directories(g_logDir);
        const auto file = (g_logDir / (name + ".log")).string<spdlog::filename_t::value_type>();
        auto logger = std::make_shared<spdlog::logger>(name, std::make_shared<spdlog::sinks::rotating_file_sink_mt>(file, kLogBytes, kLogBackups, true));
        logger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");
        logger->set_level(spdlog::level::info);
        logger->flush_on(spdlog::level::trace);
        return g_logs[name] = std::move(logger);
    } catch (const std::exception& e) {
        spdlog::error("Fusion:Debug: cannot open log {}: {}", name, e.what());
        return g_logs[name] = nullptr;
    }
}

spdlog::level::level_enum Level(std::int32_t a_level)
{
    return static_cast<spdlog::level::level_enum>(std::clamp(a_level, 0, 5));
}

// ---- Stacks and frames ----------------------------------------------------------------------------------

// Only for the stack running the calling native, which stays alive until the native returns. A raw pointer on
// purpose: dropping the last smart reference here would run CommonLib's Stack destructor, not the game's.
Stack* FindStack(std::uint32_t a_stackID)
{
    auto* vm = VM::GetSingleton();
    if (!vm) return nullptr;
    RE::BSAutoLock lock{ vm->runningStacksLock };
    const auto it = vm->allRunningStacks.find(a_stackID);
    return it != vm->allRunningStacks.end() ? it->second.get() : nullptr;
}

std::optional<std::uint32_t> Line(const StackFrame& a_frame)
{
    std::uint32_t line = 0;
    const auto* function = a_frame.owningFunction.get();
    if (function && function->TranslateIPToLineNumber(a_frame.ip, line)) return line;
    return std::nullopt;
}

std::string Describe(const StackFrame& a_frame)
{
    const auto* function = a_frame.owningFunction.get();
    if (!function) return "<unknown frame>";
    if (function->GetIsNative()) return std::format("{}.{}() - [native]", function->GetObjectTypeName().c_str(), function->GetName().c_str());
    return pure::FormatFrame(function->GetObjectTypeName().c_str(), function->GetStateName().c_str(), function->GetName().c_str(),
        function->GetSourceFilename().c_str(), Line(a_frame));
}

// The calling script's frames, innermost first, without this library's own natives and Papyrus wrappers.
std::vector<const StackFrame*> CallerFrames(const Stack* a_stack)
{
    std::vector<const StackFrame*> out;
    for (const auto* frame = a_stack ? a_stack->top : nullptr; frame; frame = frame->previousFrame) {
        const auto* function = frame->owningFunction.get();
        if (out.empty() && function && _stricmp(function->GetObjectTypeName().c_str(), kScript) == 0) continue;
        out.push_back(frame);
    }
    return out;
}

struct Caller {
    std::string script;    // "MyMod:Quest"
    std::string location;  // "MyMod:Quest.OnInit:42"
};

Caller GetCaller(const Stack* a_stack)
{
    const auto frames = CallerFrames(a_stack);
    if (frames.empty() || !frames.front()->owningFunction) return {};
    const auto& frame = *frames.front();
    const auto* function = frame.owningFunction.get();
    const auto line = Line(frame);
    return { function->GetObjectTypeName().c_str(),
        std::format("{}.{}:{}", function->GetObjectTypeName().c_str(), function->GetName().c_str(), line ? std::to_string(*line) : "?") };
}

std::shared_ptr<spdlog::logger> LoggerFor(std::string_view a_mod, const Caller& a_caller)
{
    return ModLogger(a_mod.empty() ? pure::ModFromScript(a_caller.script) : a_mod);
}

std::string JoinFrames(const std::vector<const StackFrame*>& a_frames)
{
    std::string out;
    for (const auto* frame : a_frames) out += "\n\t" + Describe(*frame);
    return out;
}

void Write(std::uint32_t a_stackID, std::string_view a_mod, std::int32_t a_level, std::string_view a_message)
{
    const auto stack = FindStack(a_stackID);
    const auto caller = GetCaller(stack);
    const auto logger = LoggerFor(a_mod, caller);
    if (logger && logger->should_log(Level(a_level))) logger->log(Level(a_level), "{} | {}", caller.location, a_message);
}

const char* StateName(Stack::State a_state)
{
    switch (a_state) {
    case Stack::State::kRunning: return "running";
    case Stack::State::kFinished: return "finished";
    case Stack::State::kWaitingOnMemory: return "waiting on memory";
    case Stack::State::kWaitingOnLatentFunction: return "waiting on latent";
    case Stack::State::kWaitingInOtherStackForCall: return "waiting in other stack (call)";
    case Stack::State::kWaitingInOtherStackForReturn: return "waiting in other stack (return)";
    case Stack::State::kWaitingInOtherStackForReturnNoPop: return "waiting in other stack (return, no pop)";
    case Stack::State::kRetryReturnNoPop: return "retry return";
    case Stack::State::kRetryCall: return "retry call";
    default: return "unknown";
    }
}

// ---- Values and objects ---------------------------------------------------------------------------------

std::string FormatValue(const Variable& a_value)
{
    using namespace RE::BSScript;
    if (a_value.is<std::nullptr_t>()) return "None";
    if (a_value.is<std::int32_t>()) return std::to_string(get<std::int32_t>(a_value));
    if (a_value.is<float>()) return std::format("{}", get<float>(a_value));
    if (a_value.is<bool>()) return get<bool>(a_value) ? "True" : "False";
    if (a_value.is<RE::BSFixedString>()) return std::format("\"{}\"", get<RE::BSFixedString>(a_value).c_str());
    if (a_value.is<Variable>()) {
        const auto* boxed = get<Variable>(a_value);
        return boxed ? "Var(" + FormatValue(*boxed) + ")" : "Var(None)";
    }
    if (a_value.is<Object>()) {
        const auto object = get<Object>(a_value);
        if (!object) return "None";
        const auto* type = object->GetTypeInfo();
        return std::format("[{} <{:08X}>]", type ? type->GetName() : "?", static_cast<std::uint32_t>(object->GetHandle()));
    }
    if (a_value.is<Struct>()) {
        const auto value = get<Struct>(a_value);
        return value && value->type ? std::format("[Struct {}]", value->type->GetName()) : "None";
    }
    if (a_value.is<Array>()) {
        const auto value = get<Array>(a_value);
        return value ? std::format("[Array size {}]", value->size()) : "None";
    }
    return "<?>";
}

// Variables in declaration order (parents first, as the object stores them), then properties read from their
// auto variables ("::Name_var"); a property with its own Get function has no stored value to show.
void DumpScript(const RE::BSScript::Object& a_object, std::vector<std::string>& a_lines)
{
    std::vector<const RE::BSScript::ObjectTypeInfo*> chain;
    for (const auto* type = a_object.GetTypeInfo(); type; type = type->GetParent()) chain.insert(chain.begin(), type);
    if (chain.empty()) return;
    a_lines.push_back(std::format("  script {}", chain.back()->GetName()));

    std::unordered_map<std::string, std::string> values;
    std::uint32_t index = 0;
    for (const auto* type : chain) {
        const auto* variables = type->GetVariableIter();
        for (std::uint32_t i = 0; i < type->GetNumVariables(); ++i, ++index) {
            const std::string name = variables[i].name.c_str();
            const auto value = FormatValue(a_object.variables[index]);
            a_lines.push_back(std::format("    var {} = {}", name, value));
            values[name] = value;
        }
    }
    for (const auto* type : chain) {
        const auto* properties = type->GetPropertyIter();
        for (std::uint32_t i = 0; i < type->GetNumProperties(); ++i) {
            const std::string name = properties[i].name.c_str();
            const auto it = values.find("::" + name + "_var");
            a_lines.push_back(std::format("    property {} = {}", name, it != values.end() ? it->second : "<computed>"));
        }
    }
}

// ---- Error capture --------------------------------------------------------------------------------------
// Every VM error reaches ErrorLogger::PostCachedError -> PostErrorImpl (virtual), but without its stack. The
// message object formats itself through BSScript::FormatError(Stack*, text, ...) when it carries one, so
// PostErrorImpl asks for the text with a capture armed on this thread and FormatError fills it in.

struct Capture {
    bool found = false;
    std::uint32_t stackID = 0;
    const void* callback = nullptr;
    std::string text;
};
thread_local Capture* t_capture = nullptr;

using FormatError_t = void(Stack*, const char*, std::int32_t, char*, std::uint64_t);
FormatError_t* g_formatError = nullptr;

void FormatErrorHook(Stack* a_stack, const char* a_text, std::int32_t a_severity, char* a_out, std::uint64_t a_size)
{
    if (auto* capture = t_capture; capture && !capture->found && a_stack) {
        capture->found = true;
        capture->stackID = a_stack->stackID;
        capture->callback = a_stack->callback.get();
        capture->text = a_text ? a_text : "";
    }
    g_formatError(a_stack, a_text, a_severity, a_out, a_size);
}

using PostErrorImpl_t = void(ErrorLogger*, const RE::BSScript::ICachedErrorMessage*, ErrorLogger::Severity);
PostErrorImpl_t* g_postErrorImpl = nullptr;

void PostErrorImplHook(ErrorLogger* a_logger, const RE::BSScript::ICachedErrorMessage* a_message, ErrorLogger::Severity a_severity)
{
    if (a_message && a_severity >= ErrorLogger::Severity::kError) {
        Capture capture;
        t_capture = &capture;
        RE::BSFixedString formatted;
        a_message->GetErrorMsg(formatted);
        t_capture = nullptr;
        if (capture.found && g_errors.Record(capture.stackID, capture.callback, capture.text)) return;
    }
    g_postErrorImpl(a_logger, a_message, a_severity);
}

bool InstallHooks(IVirtualMachine& a_vm)
{
    const auto initialized = MH_Initialize();
    if (initialized != MH_OK && initialized != MH_ERROR_ALREADY_INITIALIZED) {
        spdlog::error("Fusion:Debug: MinHook initialize failed ({})", MH_StatusToString(initialized));
        return false;
    }
    auto* formatError = reinterpret_cast<void*>(REL::Relocation<std::uintptr_t>{ ids::FormatError }.address());
    auto status = MH_CreateHook(formatError, reinterpret_cast<void*>(&FormatErrorHook), reinterpret_cast<void**>(&g_formatError));
    if (status == MH_OK) status = MH_EnableHook(formatError);
    if (status != MH_OK) {
        spdlog::error("Fusion:Debug: FormatError hook failed ({}); error capture disabled", MH_StatusToString(status));
        return false;
    }
    REL::Relocation<std::uintptr_t> vtable{ *reinterpret_cast<std::uintptr_t*>(&a_vm.GetErrorLogger()) };
    g_postErrorImpl = reinterpret_cast<PostErrorImpl_t*>(vtable.write_vfunc(1, &PostErrorImplHook));
    return true;
}

// ---- TryCall --------------------------------------------------------------------------------------------

void ReturnToCaller(std::uint32_t a_stackID, const Variable& a_result)
{
    auto* vm = VM::GetSingleton();
    if (!vm) return;
    // A Var return travels boxed, as CommonLibF4 packs every Var.
    Variable value;
    if (a_result.is<std::nullptr_t>() || a_result.is<Variable>()) {
        value = a_result;
    } else {
        value = new Variable(a_result);
    }
    vm->ReturnFromLatent(a_stackID, value);
}

class TryCallback final : public RE::BSScript::IStackCallbackFunctor {
public:
    explicit TryCallback(std::uint32_t a_caller) : _caller(a_caller) {}

    void CallQueued() override {}
    void CallCanceled() override { Finish({}, "TryCall: call canceled"); }
    void StartMultiDispatch() override {}
    void EndMultiDispatch() override {}
    void operator()(Variable a_result) override { Finish(a_result, {}); }

    void Finish(const Variable& a_result, std::string_view a_failure)
    {
        if (_done.exchange(true)) return;
        g_errors.EndTry(this);
        if (!a_failure.empty()) g_errors.Record(_caller, nullptr, a_failure);
        ReturnToCaller(_caller, a_result);
    }

private:
    std::uint32_t _caller;
    std::atomic_bool _done{ false };
};

const Variable* TryCall(IVirtualMachine& a_vm, std::uint32_t a_stackID, Global, const Variable* a_target, std::string a_function,
    std::vector<const Variable*> a_args)
{
    const auto object = AsObject(a_target);
    auto* callback = new TryCallback(a_stackID);
    const RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> owner{ callback };
    g_errors.Clear(a_stackID);
    g_errors.BeginTry(callback, a_stackID);

    std::vector<Variable> args;
    for (const auto* arg : a_args) args.push_back(arg ? *arg : Variable{});
    const bool dispatched = object && a_vm.DispatchMethodCall(object, RE::BSFixedString(a_function),
        [&](RE::BSScrapArray<Variable>& a_out) {
            for (const auto& arg : args) a_out.push_back(arg);
            return true;
        },
        owner);
    if (!dispatched) {
        const auto failure = object ? std::format("TryCall: cannot call {}", a_function) : std::string("TryCall: None object");
        // The latent wait starts when this native returns, so the answer goes out on the next task tick.
        if (const auto* tasks = F4SE::GetTaskInterface()) {
            tasks->AddTask([owner, failure] { static_cast<TryCallback*>(owner.get())->Finish({}, failure); });
        } else {
            callback->Finish({}, failure);
        }
    }
    return nullptr;
}

// ---- Natives --------------------------------------------------------------------------------------------

void DumpObject(IVirtualMachine& a_vm, std::uint32_t a_stackID, Global, const Variable* a_value, std::string a_mod)
{
    const auto stack = FindStack(a_stackID);
    const auto caller = GetCaller(stack);
    const auto logger = LoggerFor(a_mod, caller);
    if (!logger) return;
    const auto object = AsObject(a_value);
    if (!object) {
        logger->info("{} | DumpObject: {}", caller.location, a_value ? FormatValue(*a_value) : "None");
        return;
    }
    const auto handle = object->GetHandle();
    std::vector<std::string> lines;
    bool bound = false;
    if (handle != a_vm.GetObjectHandlePolicy().EmptyHandle()) {
        a_vm.ForEachBoundObject(handle, [&](RE::BSScript::Object* a_script) {
            if (a_script) DumpScript(*a_script, lines);
            bound = true;
            return RE::BSContainer::ForEachResult::kContinue;
        });
    }
    if (!bound) DumpScript(*object, lines);
    std::string text = std::format("{} | DumpObject handle {:016X}", caller.location, handle);
    for (const auto& line : lines) text += "\n" + line;
    logger->info("{}", text);
}

std::int32_t ListStacks(IVirtualMachine&, std::uint32_t a_stackID, Global, std::string a_mod)
{
    const auto caller = GetCaller(FindStack(a_stackID));
    const auto logger = LoggerFor(a_mod, caller);
    auto* vm = VM::GetSingleton();
    if (!vm) return 0;
    std::vector<std::string> lines;
    std::map<std::string, std::int32_t> byTop;
    {
        RE::BSAutoLock lock{ vm->runningStacksLock };
        for (const auto& [id, stack] : vm->allRunningStacks) {
            if (!stack) continue;
            const auto state = stack->state.get();
            // Frames of a stack another VM thread is executing change under us; only idle stacks are read.
            const bool readable = id == a_stackID || state != Stack::State::kRunning;
            const auto top = readable && stack->top ? Describe(*stack->top) : std::string("<executing>");
            lines.push_back(std::format("stack {} [{}] {} frames: {}", id, StateName(state), stack->frames, top));
            ++byTop[top];
        }
    }
    if (logger) {
        std::vector<std::pair<std::string, std::int32_t>> tops(byTop.begin(), byTop.end());
        std::ranges::stable_sort(tops, std::greater{}, [](const auto& row) { return row.second; });
        std::string text = std::format("{} | ListStacks: {} stacks", caller.location, lines.size());
        for (const auto& line : lines) text += "\n\t" + line;
        text += "\nby top frame:";
        for (const auto& [top, count] : tops) text += std::format("\n\t{:5} {}", count, top);
        logger->info("{}", text);
    }
    return static_cast<std::int32_t>(lines.size());
}

bool Assert(IVirtualMachine&, std::uint32_t a_stackID, Global, bool a_condition, std::string a_message, std::string a_mod)
{
    if (a_condition) return true;
    const auto stack = FindStack(a_stackID);
    const auto caller = GetCaller(stack);
    if (const auto logger = LoggerFor(a_mod, caller)) {
        logger->error("{} | Assertion failed: {}{}", caller.location, a_message, JoinFrames(CallerFrames(stack)));
    }
    if (g_assertNotification) {
        const auto text = std::format("Assertion failed ({}): {}", caller.location, a_message);
        RE::SendHUDMessage::ShowHUDMessage(text.c_str(), nullptr, true, true);
    }
    return false;
}
}

bool Register(IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    g_logDir = LogDirectory();
    static const bool hooked = InstallHooks(vm);
    if (!hooked) spdlog::warn("Fusion:Debug: error capture unavailable (ClearError/HasError/TryCall report nothing)");

    // Thread-safe natives run straight on the VM threads instead of waiting for the main thread.
    constexpr std::optional<bool> fast = true;

    // Logging
    vm.BindNativeMethod(kScript, "Log", +[](IVirtualMachine&, std::uint32_t a_stackID, Global, std::string a_mod, std::string a_message, std::int32_t a_level) {
        Write(a_stackID, a_mod, a_level, a_message);
    }, fast);
    vm.BindNativeMethod(kScript, "SetLogLevel", +[](Global, std::string a_mod, std::int32_t a_level) {
        if (const auto logger = ModLogger(a_mod)) logger->set_level(Level(a_level));
    }, fast);
    vm.BindNativeMethod(kScript, "GetLogLevel", +[](Global, std::string a_mod) {
        const auto logger = ModLogger(a_mod);
        return logger ? static_cast<std::int32_t>(logger->level()) : 2;
    }, fast);

    // Call stack
    vm.BindNativeMethod(kScript, "GetStackID", +[](IVirtualMachine&, std::uint32_t a_stackID, Global) {
        return static_cast<std::int32_t>(a_stackID);
    }, fast);
    vm.BindNativeMethod(kScript, "GetCallStack", +[](IVirtualMachine&, std::uint32_t a_stackID, Global) {
        const auto stack = FindStack(a_stackID);
        std::vector<std::string> out;
        for (const auto* frame : CallerFrames(stack)) out.push_back(Describe(*frame));
        return out;
    }, fast);
    vm.BindNativeMethod(kScript, "LogCallStack", +[](IVirtualMachine&, std::uint32_t a_stackID, Global, std::string a_mod, std::int32_t a_level) {
        const auto stack = FindStack(a_stackID);
        const auto caller = GetCaller(stack);
        const auto logger = LoggerFor(a_mod, caller);
        if (logger) logger->log(Level(a_level), "{} | Call stack:{}", caller.location, JoinFrames(CallerFrames(stack)));
    }, fast);

    // Assert: a HUD message needs the main thread.
    vm.BindNativeMethod(kScript, "Assert", &Assert);
    vm.BindNativeMethod(kScript, "SetAssertNotification", +[](Global, bool a_show) { g_assertNotification = a_show; }, fast);

    // Error capture
    vm.BindNativeMethod(kScript, "ClearError", +[](IVirtualMachine&, std::uint32_t a_stackID, Global) { g_errors.Clear(a_stackID); }, fast);
    vm.BindNativeMethod(kScript, "HasError", +[](IVirtualMachine&, std::uint32_t a_stackID, Global) { return g_errors.Get(a_stackID).count > 0; }, fast);
    vm.BindNativeMethod(kScript, "GetLastError", +[](IVirtualMachine&, std::uint32_t a_stackID, Global) { return g_errors.Get(a_stackID).last; }, fast);
    vm.BindNativeMethod(kScript, "GetLastErrorCount", +[](IVirtualMachine&, std::uint32_t a_stackID, Global) {
        return static_cast<std::int32_t>(g_errors.Get(a_stackID).count);
    }, fast);
    vm.BindNativeMethod(kScript, "SuppressErrors", +[](IVirtualMachine&, std::uint32_t a_stackID, Global, bool a_suppress) {
        g_errors.Suppress(a_stackID, a_suppress);
    }, fast);
    vm.BindNativeMethod(kScript, "TryCall", &TryCall, fast, true);

    // Profiling
    vm.BindNativeMethod(kScript, "StartProfile", +[](IVirtualMachine&, std::uint32_t a_stackID, Global, std::string a_name) {
        g_timers.Start(a_name, a_stackID);
    }, fast);
    vm.BindNativeMethod(kScript, "StopProfile", +[](IVirtualMachine&, std::uint32_t a_stackID, Global, std::string a_name) {
        const auto us = g_timers.Stop(a_name, a_stackID);
        return static_cast<std::int32_t>(std::min<std::int64_t>(us, std::numeric_limits<std::int32_t>::max()));
    }, fast);
    vm.BindNativeMethod(kScript, "LogProfiles", +[](IVirtualMachine&, std::uint32_t a_stackID, Global, std::string a_mod) {
        const auto caller = GetCaller(FindStack(a_stackID));
        const auto logger = LoggerFor(a_mod, caller);
        if (!logger) return;
        std::string text = std::format("{} | Timers:", caller.location);
        for (const auto& line : pure::TimerReport(g_timers.Snapshot())) text += "\n\t" + line;
        logger->info("{}", text);
    }, fast);
    vm.BindNativeMethod(kScript, "ResetProfiles", +[](Global) { g_timers.Reset(); }, fast);

    // Inspection
    vm.BindNativeMethod(kScript, "DumpObject", &DumpObject, fast);
    vm.BindNativeMethod(kScript, "ListStacks", &ListStacks, fast);

    spdlog::info("Fusion:Debug natives bound (logs in {})", g_logDir.string());
    return true;
}
}
