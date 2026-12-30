#include "pch.h"
#include "GameIDs.h"
#include "GameModeClock.h"
#include "GameModeClockPure.h"

#include <RE/B/BSScriptUtil.h>
#include <RE/B/BSScript_IVirtualMachine.h>
#include <mutex>
#include "fusionframework/CoSave.h"
#include "fusionframework/Hooks.h"
#include "fusionui/fo4/MenuRefs.h"
#undef ERROR
#undef min
#undef max

namespace fusionpapyrus::gamemode
{
    namespace
    {
        constexpr auto kScript = "Fusion:GameMode";
        GameModeClockState gameModeClock;
        using UpdateTime = void (*)(RE::GameVM*);
        UpdateTime originalUpdateTime{};
        using ScriptObject = RE::BSTSmartPointer<RE::BSScript::Object>;

        struct Request
        {
            ScriptObject object;
            std::int32_t timerID{};
            GameModeRequestState state;
        };

        struct Delivery
        {
            ScriptObject object;
            std::int32_t timerID{};
            std::uint64_t ticket{};
        };

        using Requests = std::unordered_map<RE::BSScript::Object*, Request>;
        Requests requests;
        std::mutex requestMutex;
        std::uint64_t nextTicket{};

        void Complete(RE::BSScript::Object* object, std::uint64_t ticket)
        {
            Requests::node_type retired;
            {
                const std::scoped_lock lock(requestMutex);
                const auto found = requests.find(object);
                if (found != requests.end() && found->second.state.Complete(ticket)) {
                    retired = requests.extract(found);
                }
            }
        }

        class Completion final : public RE::BSScript::IStackCallbackFunctor
        {
        public:
            Completion(ScriptObject script, std::uint64_t value) : object(std::move(script)), ticket(value) {}
            ~Completion() override { Finish(); }
            void CallQueued() override {}
            void CallCanceled() override { Finish(); }
            void StartMultiDispatch() override {}
            void EndMultiDispatch() override {}
            void operator()(RE::BSScript::Variable) override { Finish(); }

        private:
            void Finish()
            {
                if (!finished.exchange(true)) {
                    Complete(object.get(), ticket);
                }
            }

            ScriptObject object;
            std::uint64_t ticket;
            std::atomic<bool> finished{};
        };

        void RequestNextGameMode(std::monostate, ScriptObject object, std::int32_t timerID)
        {
            if (!object) {
                return;
            }
            const std::scoped_lock lock(requestMutex);
            auto& request = requests[object.get()];
            request.object = std::move(object);
            request.timerID = timerID;
            request.state.requested = true;
        }

        void CancelGameMode(std::monostate, ScriptObject object)
        {
            Requests::node_type retired;
            {
                const std::scoped_lock lock(requestMutex);
                const auto found = requests.find(object.get());
                if (found != requests.end() && found->second.state.Cancel()) {
                    retired = requests.extract(found);
                }
            }
        }

        class GameModeNative final : public RE::BSScript::NF_util::NativeFunctionBase
        {
        public:
            GameModeNative(bool cancel, RE::BSScript::TypeInfo objectType) :
                NativeFunctionBase(kScript, cancel ? "CancelGameMode" : "RequestNextGameMode",
                    cancel ? 1 : 2, true, false), cancelOnly(cancel)
            {
                // CommonLib unmarshals ScriptObject pointers but omits their parameter type inference.
                descTable.entries[0].second = objectType;
                if (!cancelOnly) {
                    descTable.entries[1].second = RE::BSScript::TypeInfo::RawType::kInt;
                }
                retType = RE::BSScript::TypeInfo::RawType::kNone;
            }

            bool HasStub() const override { return true; }

            bool MarshallAndDispatch(RE::BSScript::Variable&, RE::BSScript::Internal::VirtualMachine&,
                std::uint32_t, RE::BSScript::Variable& result, const RE::BSScript::StackFrame& frame) const override
            {
                result = nullptr;
                const auto stack = frame.parent;
                if (!stack || frame.size < descTable.paramCount) {
                    return false;
                }
                const auto page = stack->GetPageForFrame(&frame);
                const auto& argument = stack->GetStackFrameVariable(&frame, 0, page);
                if (!argument.is<RE::BSScript::Object>()) {
                    return true;
                }
                const auto object = RE::BSScript::UnpackVariable<ScriptObject>(argument);
                if (cancelOnly) {
                    CancelGameMode({}, object);
                } else {
                    const auto timerID = RE::BSScript::UnpackVariable<std::int32_t>(
                        stack->GetStackFrameVariable(&frame, 1, page));
                    RequestNextGameMode({}, object, timerID);
                }
                return true;
            }

        private:
            bool cancelOnly;
        };

        void DispatchRequests(RE::BSScript::IVirtualMachine* vm)
        {
            std::vector<Delivery> ready;
            {
                const std::scoped_lock lock(requestMutex);
                for (auto& [object, request] : requests) {
                    if (request.state.Begin(++nextTicket)) {
                        ready.push_back({ request.object, request.timerID, nextTicket });
                    }
                }
            }
            const auto& handles = vm->GetObjectHandlePolicy();
            for (const auto& request : ready) {
                const auto handle = request.object->GetHandle();
                if (!request.object->IsValid() || handle == handles.EmptyHandle() ||
                    !handles.IsHandleLoaded(handle) || !handles.IsHandleObjectAvailable(handle)) {
                    CancelGameMode({}, request.object);
                    Complete(request.object.get(), request.ticket);
                    continue;
                }
                const RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> callback{
                    new Completion(request.object, request.ticket)
                };
                const bool dispatched = vm->DispatchMethodCall(request.object, RE::BSFixedString("OnTimer"),
                    [timerID = request.timerID](RE::BSScrapArray<RE::BSScript::Variable>& arguments) {
                        arguments = RE::BSScript::detail::PackVariables(timerID);
                        return true;
                    }, callback);
                if (!dispatched) {
                    Complete(request.object.get(), request.ticket);
                }
            }
        }

        // The source games' race menu and talks stop the game; Fallout 4's do not. Not UI::GetMenuOpen: this runs on every script
        // update, and the reference it takes can leave the menu's count one too high, so the menu closes without being
        // destroyed and keeps the player's controls.
        bool InMenuMode()
        {
            static const RE::BSFixedString looksMenu("LooksMenu"), dialogueMenu("DialogueMenu");
            return RE::Main::GetSingleton()->inMenuMode || fusionui::fo4::menurefs::IsOpen(looksMenu) || fusionui::fo4::menurefs::IsOpen(dialogueMenu);
        }

        void Update(RE::GameVM* vm)
        {
            const bool gameplay = !vm->IsVMFrozen() && !InMenuMode();
            const float seconds = RE::BSTimer::GetSingleton()->delta;
            originalUpdateTime(vm);
            // The native VM counter truncates every frame to milliseconds.
            gameModeClock.Advance(seconds, gameplay);
            if (gameplay) {
                if (const auto implementation = vm->GetVM()) {
                    DispatchRequests(implementation.get());
                }
            }
        }

        float GetGameModeClock(std::monostate)
        {
            return gameModeClock.Read();
        }

        RE::TESObjectREFR* CallingReference(std::uint32_t stackID)
        {
            auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
            if (!vm) return nullptr;
            RE::BSAutoLock guard{ vm->runningStacksLock };
            const auto stack = vm->allRunningStacks.find(stackID);
            if (stack == vm->allRunningStacks.end() || !stack->second) return nullptr;
            for (const auto* frame = stack->second->top; frame; frame = frame->previousFrame) {
                const auto* function = frame->owningFunction.get();
                if (!function || function->GetIsNative()) continue;
                const auto object = frame->self.is<RE::BSScript::Object>() ? RE::BSScript::get<RE::BSScript::Object>(frame->self) : nullptr;
                return object ? RE::TESForm::GetFormByID<RE::TESObjectREFR>(static_cast<RE::TESFormID>(object->GetHandle())) : nullptr;
            }
            return nullptr;
        }

        // Fallout 4 keeps the 3D of the place the player came from through a door. The source games run no script there:
        // the Strip's street events moved Vulpes Inculta into the Tops' suite.
        bool LeftBehind(const RE::TESObjectREFR* ref)
        {
            const auto* player = RE::PlayerCharacter::GetSingleton();
            const auto* own = ref ? ref->parentCell : nullptr;
            const auto* here = player ? player->parentCell : nullptr;
            return own && here && own != here && (own->IsInterior() || here->IsInterior());
        }

        bool CanRunGameMode(RE::BSScript::IVirtualMachine&, std::uint32_t stackID, std::monostate)
        {
            const auto* vm = RE::GameVM::GetSingleton();
            const auto* main = RE::Main::GetSingleton();
            return vm && main && RE::Main::QGameSystemsShouldUpdate() && !vm->IsVMFrozen() && !InMenuMode() && !LeftBehind(CallingReference(stackID));
        }
    }

    void Load()
    {
        const auto* papyrus = F4SE::GetPapyrusInterface();
        if (!papyrus || !papyrus->Register(Register)) {
            spdlog::error("Papyrus registration failed; Fusion:GameMode natives unavailable");
        }
        fusionframework::cosave::Add({ nullptr, nullptr, Revert });
        if (!fusionframework::hooks::Install({ ids::UpdateVMTime, reinterpret_cast<void*>(&Update),
                reinterpret_cast<void**>(&originalUpdateTime) }, "Fusion:GameMode clock")) {
            spdlog::error("Fusion:GameMode clock unavailable; converted GameMode scripts will not tick");
            return;
        }
        spdlog::info("Fusion:GameMode clock active");
    }

    bool Register(RE::BSScript::IVirtualMachine* vm)
    {
        vm->BindNativeMethod(kScript, "GetGameModeClock", GetGameModeClock, true, false);
        vm->BindNativeMethod(kScript, "CanRunGameMode", CanRunGameMode, true, false);
        const auto objectType = RE::BSScript::GetTypeInfo<RE::BSScript::Object>();
        if (!objectType || !vm->BindNativeMethod(new GameModeNative(false, *objectType)) ||
            !vm->BindNativeMethod(new GameModeNative(true, *objectType))) {
            return false;
        }
        vm->SetCallableFromTasklets(kScript, "RequestNextGameMode", true);
        vm->SetCallableFromTasklets(kScript, "CancelGameMode", true);
        return true;
    }

    void Revert()
    {
        Requests retired;
        {
            const std::scoped_lock lock(requestMutex);
            retired.swap(requests);
        }
    }
}
