#include "pch.h"

#include "Store.h"
#include "StorePapyrus.h"

namespace fusionpapyrus::store {
namespace {
using Global = std::monostate;
using RE::TESForm;

Scope S(const std::string& mod, TESForm* owner, bool session)
{
    return { mod, owner ? owner->GetFormID() : 0, session };
}

template <class T>
struct Papyrus;

template <>
struct Papyrus<std::int32_t> {
    static constexpr auto kName = "Int";
    static Value To(std::int32_t v) { return v; }
    static std::int32_t From(const std::optional<Value>& v, std::int32_t def = 0)
    {
        if (!v) return def;
        if (const auto* i = std::get_if<std::int32_t>(&*v)) return *i;
        if (const auto* d = std::get_if<double>(&*v)) return static_cast<std::int32_t>(*d);
        return def;
    }
};

template <>
struct Papyrus<float> {
    static constexpr auto kName = "Float";
    static Value To(float v) { return static_cast<double>(v); }
    static float From(const std::optional<Value>& v, float def = 0.0f)
    {
        if (!v) return def;
        if (const auto* d = std::get_if<double>(&*v)) return static_cast<float>(*d);
        if (const auto* i = std::get_if<std::int32_t>(&*v)) return static_cast<float>(*i);
        return def;
    }
};

template <>
struct Papyrus<std::string> {
    static constexpr auto kName = "String";
    static Value To(std::string v) { return v; }
    static std::string From(const std::optional<Value>& v, std::string def = {})
    {
        const auto* s = v ? std::get_if<std::string>(&*v) : nullptr;
        return s ? *s : def;
    }
};

template <>
struct Papyrus<TESForm*> {
    static constexpr auto kName = "Form";
    static Value To(TESForm* v) { return FormRef{v ? v->GetFormID() : 0}; }
    static TESForm* From(const std::optional<Value>& v, TESForm* def = nullptr)
    {
        const auto* f = v ? std::get_if<FormRef>(&*v) : nullptr;
        if (!f) return def;
        return f->id ? TESForm::GetFormByID(f->id) : nullptr;
    }
};

template <class T>
void BindTyped(RE::BSScript::IVirtualMachine& vm)
{
    using P = Papyrus<T>;
    const std::string n = P::kName;
    const auto bind = [&](const std::string& name, auto fn) { vm.BindNativeMethod(kScript, name, fn, true, false); };

    bind("Set" + n, +[](Global, std::string mod, TESForm* owner, std::string key, T v, bool session) {
        return Get().Set(S(mod, owner, session), key, P::To(std::move(v)));
    });
    bind("Get" + n, +[](Global, std::string mod, TESForm* owner, std::string key, T def, bool session) {
        return P::From(Get().Get(S(mod, owner, session), key), std::move(def));
    });
    bind("ListAdd" + n, +[](Global, std::string mod, TESForm* owner, std::string key, T v, bool session) {
        return Get().ListAdd(S(mod, owner, session), key, P::To(std::move(v)));
    });
    bind("ListGet" + n, +[](Global, std::string mod, TESForm* owner, std::string key, std::int32_t index, bool session) {
        return P::From(Get().ListGet(S(mod, owner, session), key, index));
    });
    bind("ListSet" + n, +[](Global, std::string mod, TESForm* owner, std::string key, std::int32_t index, T v, bool session) {
        return Get().ListSet(S(mod, owner, session), key, index, P::To(std::move(v)));
    });
    bind("ListRemove" + n, +[](Global, std::string mod, TESForm* owner, std::string key, T v, bool all, bool session) {
        return Get().ListRemove(S(mod, owner, session), key, P::To(std::move(v)), all);
    });
    bind("ListFind" + n, +[](Global, std::string mod, TESForm* owner, std::string key, T v, bool session) {
        return Get().ListFind(S(mod, owner, session), key, P::To(std::move(v)));
    });
    bind("ListToArray" + n, +[](Global, std::string mod, TESForm* owner, std::string key, bool session) {
        std::vector<T> out;
        if (const auto list = Get().ListAll(S(mod, owner, session), key))
            for (const auto& v : *list) out.push_back(P::From(v));
        return out;
    });
    bind("MapSet" + n, +[](Global, std::string mod, TESForm* owner, std::string key, std::string mapKey, T v, bool session) {
        return Get().MapSet(S(mod, owner, session), key, mapKey, P::To(std::move(v)));
    });
    bind("MapGet" + n, +[](Global, std::string mod, TESForm* owner, std::string key, std::string mapKey, T def, bool session) {
        return P::From(Get().MapGet(S(mod, owner, session), key, mapKey), std::move(def));
    });
    bind("IntMapSet" + n, +[](Global, std::string mod, TESForm* owner, std::string key, std::int32_t mapKey, T v, bool session) {
        return Get().NumMapSet(S(mod, owner, session), key, mapKey, P::To(std::move(v)));
    });
    bind("IntMapGet" + n, +[](Global, std::string mod, TESForm* owner, std::string key, std::int32_t mapKey, T def, bool session) {
        return P::From(Get().NumMapGet(S(mod, owner, session), key, mapKey), std::move(def));
    });
}

bool Is(const Scope& s, const std::string& key, Kind kind)
{
    return Get().KindOf(s, key) == kind;
}

// ---- created-form deletion -----------------------------------------------------------------------------------
class DeleteSink final : public RE::BSTEventSink<RE::TESFormDeleteEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESFormDeleteEvent& a_event, RE::BSTEventSource<RE::TESFormDeleteEvent>*) override
    {
        // Plugin forms keep their ID across unload/reload; only a created form (0xFF) is really gone.
        if ((a_event.formID >> 24) == 0xFF) Get().ForgetForm(a_event.formID);
        return RE::BSEventNotifyControl::kContinue;
    }
};

void InstallDeleteSink()
{
    static std::once_flag once;
    std::call_once(once, [] {
        static DeleteSink sink;
        auto* source = RE::TESFormDeleteEvent::GetEventSource();
        if (source) source->RegisterSink(&sink);
        else spdlog::error("Fusion:Store: no form-delete event source; data on deleted created forms is kept until load");
    });
}
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    auto& vm = *a_vm;
    BindTyped<std::int32_t>(vm);
    BindTyped<float>(vm);
    BindTyped<std::string>(vm);
    BindTyped<TESForm*>(vm);

    const auto bind = [&](std::string_view name, auto fn) { vm.BindNativeMethod(kScript, name, fn, true, false); };
    bind("HasKey", +[](Global, std::string mod, TESForm* owner, std::string key, bool session) {
        return Get().Has(S(mod, owner, session), key);
    });
    bind("GetType", +[](Global, std::string mod, TESForm* owner, std::string key, bool session) {
        return std::to_underlying(Get().KindOf(S(mod, owner, session), key));
    });
    bind("Remove", +[](Global, std::string mod, TESForm* owner, std::string key, bool session) {
        return Get().Remove(S(mod, owner, session), key);
    });
    bind("Clear", +[](Global, std::string mod, TESForm* owner, bool session) { Get().ClearOwner(S(mod, owner, session)); });
    bind("ClearMod", +[](Global, std::string mod, bool session) { Get().ClearMod(mod, session); });
    bind("GetKeys", +[](Global, std::string mod, TESForm* owner, bool session) { return Get().Keys(S(mod, owner, session)); });
    bind("GetOwners", +[](Global, std::string mod, bool session) {
        std::vector<TESForm*> out;
        for (const auto id : Get().Owners(mod, session))
            if (auto* form = id ? TESForm::GetFormByID(id) : nullptr) out.push_back(form);
        return out;
    });

    bind("ListCount", +[](Global, std::string mod, TESForm* owner, std::string key, bool session) {
        const auto s = S(mod, owner, session);
        return Is(s, key, Kind::kList) ? Get().Count(s, key) : 0;
    });
    bind("ListRemoveAt", +[](Global, std::string mod, TESForm* owner, std::string key, std::int32_t index, bool session) {
        return Get().ListRemoveAt(S(mod, owner, session), key, index);
    });
    bind("ListClear", +[](Global, std::string mod, TESForm* owner, std::string key, bool session) {
        const auto s = S(mod, owner, session);
        return Is(s, key, Kind::kList) && Get().Remove(s, key);
    });

    bind("MapHasKey", +[](Global, std::string mod, TESForm* owner, std::string key, std::string mapKey, bool session) {
        return Get().MapGet(S(mod, owner, session), key, mapKey).has_value();
    });
    bind("MapRemove", +[](Global, std::string mod, TESForm* owner, std::string key, std::string mapKey, bool session) {
        return Get().MapRemove(S(mod, owner, session), key, mapKey);
    });
    bind("MapCount", +[](Global, std::string mod, TESForm* owner, std::string key, bool session) {
        const auto s = S(mod, owner, session);
        return Is(s, key, Kind::kStringMap) ? Get().Count(s, key) : 0;
    });
    bind("MapKeys", +[](Global, std::string mod, TESForm* owner, std::string key, bool session) {
        return Get().MapKeys(S(mod, owner, session), key);
    });
    bind("MapClear", +[](Global, std::string mod, TESForm* owner, std::string key, bool session) {
        const auto s = S(mod, owner, session);
        return Is(s, key, Kind::kStringMap) && Get().Remove(s, key);
    });

    bind("IntMapHasKey", +[](Global, std::string mod, TESForm* owner, std::string key, std::int32_t mapKey, bool session) {
        return Get().NumMapGet(S(mod, owner, session), key, mapKey).has_value();
    });
    bind("IntMapRemove", +[](Global, std::string mod, TESForm* owner, std::string key, std::int32_t mapKey, bool session) {
        return Get().NumMapRemove(S(mod, owner, session), key, mapKey);
    });
    bind("IntMapCount", +[](Global, std::string mod, TESForm* owner, std::string key, bool session) {
        const auto s = S(mod, owner, session);
        return Is(s, key, Kind::kNumMap) ? Get().Count(s, key) : 0;
    });
    bind("IntMapKeys", +[](Global, std::string mod, TESForm* owner, std::string key, bool session) {
        std::vector<std::int32_t> out;
        for (const auto k : Get().NumMapKeys(S(mod, owner, session), key)) out.push_back(static_cast<std::int32_t>(k));
        return out;
    });
    bind("IntMapClear", +[](Global, std::string mod, TESForm* owner, std::string key, bool session) {
        const auto s = S(mod, owner, session);
        return Is(s, key, Kind::kNumMap) && Get().Remove(s, key);
    });
    return true;
}

fusionframework::cosave::Handler CoSaveHandler()
{
    return {
        [](const F4SE::SerializationInterface* serial) {
            const auto bytes = Get().Serialize();
            if (bytes.size() > std::numeric_limits<std::uint32_t>::max() ||
                !serial->WriteRecord(kRecordType, kRecordVersion, bytes.data(), static_cast<std::uint32_t>(bytes.size())))
                spdlog::error("Fusion:Store: could not write {} bytes to the co-save", bytes.size());
        },
        [](const F4SE::SerializationInterface* serial, std::uint32_t type, std::uint32_t version, std::uint32_t length) {
            if (type != kRecordType) return false;
            std::vector<std::uint8_t> bytes(length);
            if (serial->ReadRecordData(bytes.data(), length) != length) {
                spdlog::error("Fusion:Store: co-save record truncated; store is empty");
            } else if (version != kRecordVersion) {
                spdlog::error("Fusion:Store: co-save record version {} is not {}; store is empty", version, kRecordVersion);
            } else if (!Get().Deserialize(bytes, [&](FormID id) { return serial->ResolveFormID(id); })) {
                spdlog::error("Fusion:Store: co-save record is malformed; store is empty");
            }
            return true;
        },
        [] {
            Get().Revert();
            InstallDeleteSink();
        },
    };
}
}
