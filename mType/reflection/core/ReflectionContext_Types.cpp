#include "ReflectionContext.hpp"
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

// MYT-544: Class handles of every kind but class — arrays (MYT-600),
// interfaces, primitives, type parameters and the built-in Promise (MYT-653). Each is a HandleType::CLASS id
// with a TypeMirrorRecord in typeMirrors and a dedup key: the canonical string
// (arrays, primitives), the definition (open interfaces), closedHandleKey
// (closed interfaces) or (declarer, index) (type parameters).
namespace reflection
{
    int64_t ReflectionContext::addTypeMirror(TypeMirrorRecord record)
    {
        const int64_t handle = nextId();
        typeMirrors.emplace(handle, std::move(record));
        handleTypeMap[handle] = HandleType::CLASS;
        return handle;
    }

    const TypeMirrorRecord* ReflectionContext::typeMirror(int64_t handle) const
    {
        auto it = typeMirrors.find(handle);
        if (it != typeMirrors.end())
        {
            return &it->second;
        }
        throwIfStale(handle);
        return nullptr;
    }

    int64_t ReflectionContext::getOrCreateArrayClassHandle(const ::types::UnifiedTypePtr& arrayType)
    {
        if (!arrayType || !arrayType->isArray())
        {
            throw std::invalid_argument("getOrCreateArrayClassHandle: an array type is required");
        }
        const std::string canonical = arrayType->toCanonicalString();
        auto it = canonicalStringToHandle.find(canonical);
        if (it != canonicalStringToHandle.end())
        {
            return it->second;
        }
        TypeMirrorRecord record;
        record.kind = TypeMirrorKind::Array;
        record.type = arrayType;
        const int64_t handle = addTypeMirror(std::move(record));
        canonicalStringToHandle[canonical] = handle;
        return handle;
    }

    ::types::UnifiedTypePtr ReflectionContext::getArrayType(int64_t handle) const
    {
        const TypeMirrorRecord* record = typeMirror(handle);
        return record && record->kind == TypeMirrorKind::Array ? record->type : nullptr;
    }

    int64_t ReflectionContext::getOrCreateInterfaceHandle(
        const std::shared_ptr<runtimeTypes::klass::InterfaceDefinition>& iface)
    {
        if (!iface)
        {
            throw std::invalid_argument("getOrCreateInterfaceHandle: iface cannot be null");
        }
        auto it = interfaceToHandle.find(iface.get());
        if (it != interfaceToHandle.end())
        {
            return it->second;
        }
        TypeMirrorRecord record;
        record.kind = TypeMirrorKind::Interface;
        record.type = ::types::UnifiedType::interfaceType(iface->getName());
        record.iface = iface;
        record.ifaceIdentity = iface.get();
        const int64_t handle = addTypeMirror(std::move(record));
        typeMirrors.at(handle).openHandle = handle;
        interfaceToHandle[iface.get()] = handle;
        return handle;
    }

    int64_t ReflectionContext::getOrCreateClosedInterfaceHandle(
        const std::shared_ptr<runtimeTypes::klass::InterfaceDefinition>& iface, const ::types::UnifiedTypePtr& reified)
    {
        if (!iface || !reified)
        {
            throw std::invalid_argument("getOrCreateClosedInterfaceHandle: iface and reified are required");
        }
        const std::string key = closedHandleKey(iface.get(), reified->toCanonicalString());
        auto it = canonicalStringToHandle.find(key);
        if (it != canonicalStringToHandle.end())
        {
            return it->second;
        }
        TypeMirrorRecord record;
        record.kind = TypeMirrorKind::Interface;
        record.type = reified;
        record.iface = iface;
        record.ifaceIdentity = iface.get();
        record.openHandle = getOrCreateInterfaceHandle(iface);
        const int64_t handle = addTypeMirror(std::move(record));
        canonicalStringToHandle[key] = handle;
        return handle;
    }

    int64_t ReflectionContext::getOrCreatePrimitiveHandle(const ::types::UnifiedTypePtr& primitive,
                                                          const std::string& name)
    {
        auto it = canonicalStringToHandle.find(name);
        if (it != canonicalStringToHandle.end())
        {
            return it->second;
        }
        TypeMirrorRecord record;
        record.kind = TypeMirrorKind::Primitive;
        record.type = primitive;
        record.name = name;
        const int64_t handle = addTypeMirror(std::move(record));
        canonicalStringToHandle[name] = handle;
        return handle;
    }

    int64_t ReflectionContext::getOrCreatePromiseHandle(const ::types::UnifiedTypePtr& promiseType)
    {
        if (!promiseType)
        {
            throw std::invalid_argument("getOrCreatePromiseHandle: a Promise type is required");
        }
        const std::string canonical = promiseType->toCanonicalString();
        auto it = canonicalStringToHandle.find(canonical);
        if (it != canonicalStringToHandle.end())
        {
            return it->second;
        }
        // A closed Promise points at the open one, made first.
        const int64_t open = promiseType->isParameterized()
                                 ? getOrCreatePromiseHandle(::types::UnifiedType::classType(promiseType->getName()))
                                 : 0;
        TypeMirrorRecord record;
        record.kind = TypeMirrorKind::Promise;
        record.type = promiseType;
        record.name = promiseType->getName();
        const int64_t handle = addTypeMirror(std::move(record));
        typeMirrors.at(handle).openHandle = open != 0 ? open : handle;
        canonicalStringToHandle[canonical] = handle;
        return handle;
    }

    int64_t ReflectionContext::getOrCreateTypeParameterHandle(const TypeParameterSpec& spec)
    {
        const auto key = std::make_pair(spec.declarer, spec.index);
        auto it = typeParameterHandles.find(key);
        if (it != typeParameterHandles.end())
        {
            // An interface declarer the registry dropped without telling us
            // (the address may be reused): the record goes, a new one follows.
            const TypeMirrorRecord& existing = typeMirrors.at(it->second);
            if (existing.ifaceIdentity == nullptr || !existing.iface.expired())
            {
                return it->second;
            }
            releaseHandle(it->second);
        }
        TypeMirrorRecord record;
        record.kind = TypeMirrorKind::TypeParameter;
        record.type = ::types::UnifiedType::genericParam(spec.name);
        record.declarer = spec.declarer;
        record.declarerHandle = spec.declarerHandle;
        record.ownerHandle = spec.ownerHandle;
        record.index = spec.index;
        record.name = spec.name;
        record.bounds = spec.bounds;
        record.iface = spec.iface;
        if (!spec.iface.expired()) record.ifaceIdentity = spec.declarer;
        const int64_t handle = addTypeMirror(std::move(record));
        typeParameterHandles[key] = handle;
        return handle;
    }

    std::shared_ptr<runtimeTypes::klass::InterfaceDefinition> ReflectionContext::getInterface(int64_t handle)
    {
        const TypeMirrorRecord* record = typeMirror(handle);
        if (!record || record->kind != TypeMirrorKind::Interface)
        {
            return nullptr;
        }
        if (auto iface = record->iface.lock())
        {
            return iface;
        }
        // Dropped from the registry by a path that fired no hook: retire the
        // interface's handles, then report this one as stale.
        const auto* identity = static_cast<const runtimeTypes::klass::InterfaceDefinition*>(record->ifaceIdentity);
        std::unordered_set<int64_t> owned;
        for (const auto& [id, other] : typeMirrors)
        {
            if (other.kind == TypeMirrorKind::Interface && other.ifaceIdentity == identity) owned.insert(id);
        }
        releaseOwned(std::move(owned));
        throwIfStale(handle);
        throw std::logic_error("getInterface: a released handle must be stale");
    }

    void ReflectionContext::releaseTypeMirror(int64_t handle)
    {
        auto it = typeMirrors.find(handle);
        if (it == typeMirrors.end())
        {
            return;
        }
        const TypeMirrorRecord& record = it->second;
        auto eraseKey = [&](const std::string& key) {
            auto keyIt = canonicalStringToHandle.find(key);
            if (keyIt != canonicalStringToHandle.end() && keyIt->second == handle) canonicalStringToHandle.erase(keyIt);
        };
        switch (record.kind)
        {
        case TypeMirrorKind::Array:
            if (record.type) eraseKey(record.type->toCanonicalString());
            break;
        case TypeMirrorKind::Primitive:
            eraseKey(record.name);
            break;
        case TypeMirrorKind::Promise:
            if (record.type) eraseKey(record.type->toCanonicalString());
            break;
        case TypeMirrorKind::Interface:
            if (record.openHandle == handle)
            {
                auto openIt = interfaceToHandle.find(record.ifaceIdentity);
                if (openIt != interfaceToHandle.end() && openIt->second == handle) interfaceToHandle.erase(openIt);
            }
            else if (record.type)
            {
                eraseKey(closedHandleKey(record.ifaceIdentity, record.type->toCanonicalString()));
            }
            break;
        case TypeMirrorKind::TypeParameter:
        {
            auto paramIt = typeParameterHandles.find(std::make_pair(record.declarer, record.index));
            if (paramIt != typeParameterHandles.end() && paramIt->second == handle) typeParameterHandles.erase(paramIt);
            break;
        }
        }
        typeMirrors.erase(it);
    }
}
