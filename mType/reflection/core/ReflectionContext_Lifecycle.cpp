#include "ReflectionContext.hpp"
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <string>
#include <typeinfo>
#include <unordered_set>
#include <utility>
#include <vector>
#include "../../constants/StdlibContract.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/NativeContext.hpp"
#include "../../errors/RuntimeException.hpp"
#include "ReflectionErrors.hpp"

namespace reflection
{
    namespace
    {
        // MYT-540: the one process-wide reflection value. It hands every
        // context a fresh epoch when it is created and at each reset, so an id
        // is unique across all interpreters and rebuilds of the process and an
        // id from another interpreter is told apart from a stale one. It holds
        // no reflection objects.
        std::atomic<uint32_t> nextEpoch{1};

        uint32_t takeEpoch()
        {
            const uint32_t taken = nextEpoch.fetch_add(1, std::memory_order_relaxed);
            if (taken == 0 || taken > ReflectionId::MAX_EPOCH)
            {
                throw errors::RuntimeException("Reflection epochs exhausted");
            }
            return taken;
        }

        bool epochWasIssued(uint32_t epoch)
        {
            return epoch != 0 && epoch < nextEpoch.load(std::memory_order_relaxed);
        }

        // The Environment service key of the reflection context.
        environment::Environment::ServiceKey serviceKey()
        {
            return &typeid(ReflectionContext);
        }

        // Whether `type` is the class `name` or mentions it (an array element,
        // a type argument), compared by exact name.
        bool typeNamesClass(const ::types::UnifiedTypePtr& type, const std::string& name)
        {
            if (!type) return false;
            if (type->isArray()) return typeNamesClass(type->getElementType(), name);
            if (type->getName() == name) return true;
            for (const auto& argument : type->getTypeArguments())
            {
                if (typeNamesClass(argument, name)) return true;
            }
            return false;
        }
    }

    ReflectionContext::ReflectionContext(const environment::Environment& owner) : owner(owner), epoch(takeEpoch())
    {
    }

    int64_t ReflectionContext::nextId()
    {
        if (nextSerial > ReflectionId::MAX_SERIAL)
        {
            throw errors::RuntimeException("Reflection handles exhausted in this environment");
        }
        return ReflectionId::make(epoch, nextSerial++);
    }

    void ReflectionContext::throwIfStale(int64_t id) const
    {
        const uint32_t idEpoch = ReflectionId::epochOf(id);
        const uint32_t serial = ReflectionId::serialOf(id);
        if (serial == 0)
        {
            return;
        }
        if (idEpoch == epoch)
        {
            if (serial < nextSerial && handleTypeMap.find(id) == handleTypeMap.end())
            {
                ReflectionErrors::raise(owner, ReflectionErrors::Kind::IllegalState,
                                        "Stale reflection handle: its class was unloaded");
            }
            return;
        }
        if (std::find(pastEpochs.begin(), pastEpochs.end(), idEpoch) != pastEpochs.end())
        {
            ReflectionErrors::raise(
                owner, ReflectionErrors::Kind::IllegalState,
                "Stale reflection handle: issued before the environment was rebuilt (epoch " +
                    std::to_string(idEpoch) + ", current " + std::to_string(epoch) + ")");
        }
        if (epochWasIssued(idEpoch))
        {
            throw errors::RuntimeException("Reflection handle belongs to another interpreter");
        }
    }

    void ReflectionContext::dropAll()
    {
        classHandles.clear();
        classToHandle.clear();
        members.clear();
        annotationHandles.clear();
        annotationPtrToHandle.clear();
        handleTypeMap.clear();
        closedHandleReified.clear();
        canonicalStringToHandle.clear();
        typeMirrors.clear();
        interfaceToHandle.clear();
        typeParameterHandles.clear();
        classMirrors.clear();
    }

    void ReflectionContext::reset()
    {
        dropAll();
        libraryMirrors.clear();  // MYT-556
        // MYT-543: the rebuilt environment has new reflect-library classes.
        mirrorFactory.invalidate();
        pastEpochs.push_back(epoch);
        epoch = takeEpoch();
        nextSerial = 1;
    }

    ReflectionContext& ReflectionContext::install(environment::Environment& env)
    {
        if (auto* existing = find(env))
        {
            return *existing;
        }
        auto context = std::make_shared<ReflectionContext>(env);
        ReflectionContext* raw = context.get();
        environment::Environment::ServiceHooks hooks;
        hooks.onReset = [raw]() { raw->reset(); };
        hooks.onClassRemoved = [raw](const runtimeTypes::klass::ClassDefinition& classDef) {
            raw->onClassRemoved(classDef);
        };
        hooks.onInterfaceRemoved = [raw](const runtimeTypes::klass::InterfaceDefinition& iface) {
            raw->onInterfaceRemoved(iface);
        };
        env.installService(serviceKey(), std::move(context), std::move(hooks));
        return *raw;
    }

    ReflectionContext* ReflectionContext::find(const environment::Environment& env)
    {
        return static_cast<ReflectionContext*>(env.findService(serviceKey()));
    }

    ReflectionContext& ReflectionContext::of(const environment::Environment& env)
    {
        if (auto* context = find(env))
        {
            return *context;
        }
        throw errors::RuntimeException("Reflection is not installed in this environment");
    }

    ReflectionContext& ReflectionContext::of(void* userData, const environment::NativeContext& ctx)
    {
        if (userData)
        {
            return *static_cast<ReflectionContext*>(userData);
        }
        if (ctx.env)
        {
            return of(*ctx.env);
        }
        throw errors::RuntimeException("Reflection is not available: the native call has no environment");
    }

    void ReflectionContext::collectNaming(const std::string& name, std::unordered_set<int64_t>& owned) const
    {
        for (const auto& [handle, type] : closedHandleReified)
        {
            if (typeNamesClass(type, name)) owned.insert(handle);
        }
        // Arrays and closed interfaces; an open interface of the same name is
        // another type (a class and an interface may share a name).
        for (const auto& [handle, record] : typeMirrors)
        {
            // MYT-653: a closed Promise goes with a class its arguments name;
            // a dropped class that is itself named Promise is another type.
            if (record.kind == TypeMirrorKind::Promise && record.type)
            {
                for (const auto& argument : record.type->getTypeArguments())
                {
                    if (typeNamesClass(argument, name)) owned.insert(handle);
                }
                continue;
            }
            const bool mentions = record.kind == TypeMirrorKind::Array ||
                                  (record.kind == TypeMirrorKind::Interface && record.type &&
                                   record.type->isParameterized());
            if (mentions && typeNamesClass(record.type, name)) owned.insert(handle);
        }
    }

    void ReflectionContext::releaseOwned(std::unordered_set<int64_t> owned)
    {
        // Nothing reflected (the common case: every unused interface is
        // removed after a run): keep the query cache.
        if (owned.empty())
        {
            return;
        }
        // MYT-544: the type parameters an owned class or interface declares
        // (its own and its methods').
        for (const auto& [handle, record] : typeMirrors)
        {
            if (record.kind == TypeMirrorKind::TypeParameter && owned.count(record.ownerHandle))
            {
                owned.insert(handle);
            }
        }
        // MYT-542: members declared by an owned class. A member a subclass
        // inherits is declared by the ancestor and stays.
        std::vector<int64_t> others;
        members.collectDeclaredBy(owned, others);
        for (const auto& [handle, info] : annotationHandles)
        {
            if (owned.count(info.ownerClassHandle)) others.push_back(handle);
        }
        // Members first: their dedup keys name the class handle.
        for (int64_t handle : others)
        {
            releaseHandle(handle);
        }
        for (int64_t handle : owned)
        {
            releaseHandle(handle);
        }
        // Lookups through a removed class (an inherited member's cached
        // query, keyed by the subclass handle) must not outlive it.
        members.dropQueryCache();
    }

    void ReflectionContext::onClassRemoved(const runtimeTypes::klass::ClassDefinition& classDef)
    {
        // MYT-550: a cached call target may dispatch on the removed class.
        members.forgetInvocationTargets();
        // MYT-543: unloading a reflect-library class (Field, ...) retires every
        // mirror built from it; mirrors are rebuilt from the next load.
        if (mirrorFactory.isMirrorClass(&classDef))
        {
            dropMirrors();
            mirrorFactory.invalidate();
        }
        // MYT-556: a Library of the class's library is from an earlier load
        // once the library goes (a reload makes a new one).
        if (!classDef.getOrigin().library.empty())
        {
            libraryMirrors.erase(classDef.getOrigin().library);
        }
        if (classDef.getName() == constants::stdlib::reflect::LIBRARY)
        {
            libraryMirrors.clear();
        }
        std::unordered_set<int64_t> owned;
        for (const auto& [handle, definition] : classHandles)
        {
            if (definition.get() == &classDef) owned.insert(handle);
        }
        collectNaming(classDef.getName(), owned);
        releaseOwned(std::move(owned));
    }

    void ReflectionContext::onInterfaceRemoved(const runtimeTypes::klass::InterfaceDefinition& iface)
    {
        std::unordered_set<int64_t> owned;
        for (const auto& [handle, record] : typeMirrors)
        {
            if (record.kind == TypeMirrorKind::Interface && record.ifaceIdentity == &iface) owned.insert(handle);
        }
        collectNaming(iface.getName(), owned);
        releaseOwned(std::move(owned));
    }

    void ReflectionContext::releaseHandle(int64_t handle)
    {
        auto typeIt = handleTypeMap.find(handle);
        if (typeIt == handleTypeMap.end())
        {
            return;
        }
        const HandleType type = typeIt->second;
        handleTypeMap.erase(typeIt);
        switch (type)
        {
        case HandleType::CLASS: releaseClassHandle(handle); break;
        case HandleType::FIELD:
        case HandleType::METHOD:
        case HandleType::CONSTRUCTOR: members.erase(handle); break;
        case HandleType::ANNOTATION: releaseAnnotationHandle(handle); break;
        }
    }

    void ReflectionContext::releaseClassHandle(int64_t handle)
    {
        classMirrors.erase(handle);
        // MYT-544 (MYT-600): arrays, interfaces, primitives and type
        // parameters live only in typeMirrors.
        if (typeMirrors.count(handle))
        {
            releaseTypeMirror(handle);
            return;
        }

        // Closed-form entries first, while the base definition is known.
        auto classIt = classHandles.find(handle);
        auto closedIt = closedHandleReified.find(handle);
        if (closedIt != closedHandleReified.end())
        {
            if (closedIt->second && classIt != classHandles.end())
            {
                canonicalStringToHandle.erase(
                    closedHandleKey(classIt->second.get(), closedIt->second->toCanonicalString()));
            }
            closedHandleReified.erase(closedIt);
        }

        if (classIt != classHandles.end())
        {
            // Only the open-form handle is in classToHandle.
            auto ownIt = classToHandle.find(classIt->second.get());
            if (ownIt != classToHandle.end() && ownIt->second == handle)
            {
                classToHandle.erase(ownIt);
            }
            classHandles.erase(classIt);
        }
    }

    void ReflectionContext::releaseAnnotationHandle(int64_t handle)
    {
        auto annoIt = annotationHandles.find(handle);
        if (annoIt == annotationHandles.end())
        {
            return;
        }
        if (annoIt->second.annotation)
        {
            annotationPtrToHandle.erase(reinterpret_cast<std::uintptr_t>(annoIt->second.annotation.get()));
        }
        annotationHandles.erase(annoIt);
    }
}
