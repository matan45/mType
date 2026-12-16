#include "ReflectionContext.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>
#include "InterfaceMemberLookup.hpp"
#include "../../vm/MethodSignature.hpp"
#include "../../environment/Environment.hpp"

// MYT-544: the methods an interface mirror lists. A closed interface handle
// ("Comparable<Int>") lists the open interface's methods, declared by the
// open handle, as a closed class does (closed member views are MYT-558).
namespace reflection
{
    namespace
    {
        using MethodPtr = std::shared_ptr<runtimeTypes::klass::MethodDefinition>;

        // MYT-550: by signature, so same-arity overloads (f(int), f(string))
        // are each listed; a nearer interface's method hides a farther one's.
        std::string signatureKey(const runtimeTypes::klass::MethodDefinition& method)
        {
            return vm::MethodSignature::fromMethodDefinition(&method).toMangledName(std::string(), false);
        }
    }

    int64_t ReflectionContext::openInterfaceHandle(int64_t classHandle) const
    {
        const TypeMirrorRecord* record = typeMirror(classHandle);
        return record && record->kind == TypeMirrorKind::Interface ? record->openHandle : 0;
    }

    const std::vector<MethodPtr>& ReflectionContext::interfaceMethodsOf(int64_t openHandle)
    {
        auto iface = getInterface(openHandle);  // the stale error when it is gone
        TypeMirrorRecord& record = typeMirrors.at(openHandle);
        if (!record.methodsBuilt)
        {
            record.methods = InterfaceMemberLookup::abstractMethods(*iface);
            record.methodsBuilt = true;
        }
        return record.methods;
    }

    std::vector<std::pair<int64_t, MethodPtr>> ReflectionContext::interfaceMethodHits(
        const std::shared_ptr<environment::Environment>& env, int64_t openHandle, bool declaredOnly)
    {
        std::vector<std::pair<int64_t, MethodPtr>> hits;
        std::unordered_set<std::string> seen;
        auto appendOwn = [&](int64_t handle) {
            for (const auto& method : interfaceMethodsOf(handle))
            {
                if (seen.insert(signatureKey(*method)).second) hits.emplace_back(handle, method);
            }
        };
        appendOwn(openHandle);
        if (declaredOnly || !env)
        {
            return hits;
        }
        auto iface = getInterface(openHandle);
        for (const auto& parent : InterfaceMemberLookup::superInterfaces(*iface, *env))
        {
            appendOwn(getOrCreateInterfaceHandle(parent));
        }
        return hits;
    }
}
