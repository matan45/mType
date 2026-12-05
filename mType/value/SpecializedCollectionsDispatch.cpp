#include "SpecializedCollections.hpp"
#include "NativeArray.hpp"
#include "../constants/StdlibContract.hpp"

// MYT-570: method dispatch for store-backed HashMap / HashSet instances.
// Every path that can call a method on one (interpreter CALL_METHOD family,
// JIT helpers, VirtualMachine::invokeMethod, the JIT call-site gate) goes
// through isInterceptedMethod / invoke, so the intercept list exists once:
// constants::stdlib::{hashMap,hashSet}::NATIVE_STORE_METHODS.

namespace value
{
    namespace stdlib = ::constants::stdlib;

    namespace
    {
        template <size_t N>
        bool isListed(const stdlib::ContractMethod (&methods)[N],
                      std::string_view methodName, size_t argCount) noexcept
        {
            if (methodName.empty()) return false;
            for (const auto& method : methods)
            {
                // Arity and first letter first: most entries are rejected
                // without measuring the contract name (hot path, every call).
                if (method.arity == argCount && method.name[0] == methodName.front() &&
                    methodName == method.name)
                {
                    return true;
                }
            }
            return false;
        }
    }

    bool SpecializedCollectionStorage::isInterceptedMethod(Kind kind, std::string_view methodName,
                                                           size_t argCount) noexcept
    {
        return kind == Kind::MAP
            ? isListed(stdlib::hashMap::NATIVE_STORE_METHODS, methodName, argCount)
            : isListed(stdlib::hashSet::NATIVE_STORE_METHODS, methodName, argCount);
    }

    bool SpecializedCollectionStorage::isSpecializedMethod(const std::string& methodName, size_t argCount) const
    {
        return isInterceptedMethod(kind_, methodName, argCount);
    }

    bool SpecializedCollectionStorage::invoke(std::string_view methodName, std::span<const Value> args,
                                              environment::Environment* env, Value& out)
    {
        if (!isInterceptedMethod(kind_, methodName, args.size())) return false;
        if (!acceptsArguments(args.empty() ? nullptr : &args[0])) return false;
        return invokeIntercepted(methodName, args, env, out);
    }

    // The kind-specific names (put/get/add/contains, the hot ones) are tested
    // before the shared size/empty/clear, the order the dispatch had before
    // MYT-570 unified it.
    bool SpecializedCollectionStorage::invokeIntercepted(std::string_view methodName,
                                                         std::span<const Value> args,
                                                         environment::Environment* env, Value& out)
    {
        const bool handled = kind_ == Kind::MAP
            ? invokeMap(methodName, args, env, out)
            : invokeSet(methodName, args, env, out);
        return handled || invokeShared(methodName, out);
    }

    // size / empty / clear have the same names on maps and sets
    // (StdlibContract.hpp hashSet::SIZE etc. alias hashMap's).
    bool SpecializedCollectionStorage::invokeShared(std::string_view methodName, Value& out)
    {
        if (methodName == stdlib::hashMap::SIZE)
        {
            out = static_cast<int64_t>(size());
            return true;
        }
        if (methodName == stdlib::hashMap::EMPTY)
        {
            out = empty();
            return true;
        }
        if (methodName == stdlib::hashMap::CLEAR)
        {
            clear();
            out = std::monostate{};
            return true;
        }
        return false;
    }

    bool SpecializedCollectionStorage::invokeMap(std::string_view methodName, std::span<const Value> args,
                                                 environment::Environment* env, Value& out)
    {
        if (methodName == stdlib::hashMap::PUT)
        {
            Value oldValue;
            if (!put(args[0], args[1], oldValue)) oldValue = nullptr;
            out = std::move(oldValue);
            return true;
        }
        if (methodName == stdlib::hashMap::GET)
        {
            Value result;
            if (!get(args[0], result)) result = nullptr;
            out = std::move(result);
            return true;
        }
        if (methodName == stdlib::hashMap::CONTAINS_KEY)
        {
            out = containsKey(args[0]);
            return true;
        }
        if (methodName == stdlib::hashMap::REMOVE)
        {
            out = remove(args[0]);
            return true;
        }
        if (methodName == stdlib::hashMap::GET_KEYS || methodName == stdlib::hashMap::TO_ARRAY)
        {
            out = materializeKeys(env);
            return true;
        }
        if (methodName == stdlib::hashMap::GET_VALUES)
        {
            out = materializeValues();
            return true;
        }
        return false;
    }

    bool SpecializedCollectionStorage::invokeSet(std::string_view methodName, std::span<const Value> args,
                                                 environment::Environment* env, Value& out)
    {
        if (methodName == stdlib::hashSet::ADD)
        {
            out = add(args[0]);
            return true;
        }
        if (methodName == stdlib::hashSet::CONTAINS)
        {
            out = contains(args[0]);
            return true;
        }
        if (methodName == stdlib::hashSet::REMOVE)
        {
            out = remove(args[0]);
            return true;
        }
        if (methodName == stdlib::hashSet::TO_ARRAY)
        {
            out = materializeKeys(env);
            return true;
        }
        return false;
    }
}
