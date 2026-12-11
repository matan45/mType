#include "NativeStoreCallGate.hpp"
#include <cstdint>
#include "ic/InlineCacheTypes.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/SignatureUtils.hpp"
#include "../../value/SpecializedCollections.hpp"
#include "../../constants/StdlibContract.hpp"

namespace vm::jit
{
    namespace
    {
        namespace stdlib = ::constants::stdlib;
        using Storage = value::SpecializedCollectionStorage;

        // The store kind a class can carry, or false for any other class.
        bool storeKindOf(const runtimeTypes::klass::ClassDefinition* shape, Storage::Kind& kind)
        {
            if (!shape) return false;
            const std::string& className = shape->getName();
            if (className == stdlib::hashMap::NAME)
            {
                kind = Storage::Kind::MAP;
                return true;
            }
            if (className == stdlib::hashSet::NAME)
            {
                kind = Storage::Kind::SET;
                return true;
            }
            return false;
        }
    }

    bool siteMayReachNativeStore(const ic::MethodInlineCache& cache,
                                 const std::string& rawMethodName,
                                 size_t argCount)
    {
        // Only these two states reach the inlined / direct emitters; an
        // uninitialised or megamorphic site already takes the generic call.
        if (cache.state != ic::ICState::MONOMORPHIC && cache.state != ic::ICState::POLYMORPHIC)
            return false;

        const std::string methodName = runtimeTypes::klass::SignatureUtils::extractSimpleName(rawMethodName);
        for (uint8_t i = 0; i < cache.entryCount; ++i)
        {
            Storage::Kind kind;
            if (storeKindOf(cache.entries[i].shape, kind) &&
                Storage::isInterceptedMethod(kind, methodName, argCount))
            {
                return true;
            }
        }
        return false;
    }
}
