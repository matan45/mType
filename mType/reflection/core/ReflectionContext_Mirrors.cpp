#include "ReflectionContext.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include "ReflectionErrors.hpp"
#include "../../constants/StdlibContract.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../value/NativeArray.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueShim.hpp"

namespace reflection
{
    using Kind = ReflectionErrors::Kind;

    std::string ReflectionContext::canonicalClassName(int64_t classHandle) const
    {
        // MYT-544: "Num[]", "Comparable<Int>" / "Comparable", "int", "T".
        if (const TypeMirrorRecord* record = typeMirror(classHandle))
        {
            const bool named = record->kind == TypeMirrorKind::Primitive ||
                               record->kind == TypeMirrorKind::TypeParameter;
            return named ? record->name : record->type->toCanonicalString();
        }
        auto classDef = getClass(classHandle);
        if (!classDef)
        {
            throw errors::RuntimeException("Invalid class handle");
        }
        // Closed handles render the parameterized form ("Box<Int>").
        if (auto reified = getReifiedType(classHandle))
        {
            return reified->toCanonicalString();
        }
        return classDef->getName();
    }

    value::Value* ReflectionContext::mirrorSlot(int64_t handle, HandleType kind)
    {
        switch (kind)
        {
            case HandleType::CLASS:
                return &classMirrors[handle];
            case HandleType::FIELD:
            case HandleType::METHOD:
            case HandleType::CONSTRUCTOR:
                return members.mirrorSlot(handle);
            case HandleType::ANNOTATION:
            {
                auto it = annotationHandles.find(handle);
                return it != annotationHandles.end() ? &it->second.mirror : nullptr;
            }
        }
        return nullptr;
    }

    value::Value ReflectionContext::createMirror(const std::shared_ptr<environment::Environment>& env,
                                                 int64_t handle, HandleType kind)
    {
        switch (kind)
        {
            case HandleType::CLASS:
                return mirrorFactory.create(env, kind, handle, canonicalClassName(handle), 0);
            case HandleType::FIELD:
            {
                const FieldMirror* record = members.field(handle);
                return mirrorFactory.create(env, kind, handle, record->fieldName, record->declaringClass);
            }
            case HandleType::METHOD:
            {
                const MethodMirror* record = members.method(handle);
                return mirrorFactory.create(env, kind, handle, record->methodName, record->declaringClass);
            }
            case HandleType::CONSTRUCTOR:
                // MYT-551: the class it instantiates (Box<Int> for a closed view).
                return mirrorFactory.create(env, kind, handle, std::string(),
                                            members.constructor(handle)->declaringClass);
            case HandleType::ANNOTATION:
                return mirrorFactory.create(env, kind, handle, std::string(), 0);
        }
        throw errors::RuntimeException("Invalid reflection handle");
    }

    value::Value ReflectionContext::mirrorOf(const std::shared_ptr<environment::Environment>& env, int64_t handle)
    {
        auto typeIt = handleTypeMap.find(handle);
        if (typeIt == handleTypeMap.end())
        {
            throwIfStale(handle);
            throw errors::RuntimeException("Invalid reflection handle");
        }
        value::Value* slot = mirrorSlot(handle, typeIt->second);
        if (!slot)
        {
            throw errors::RuntimeException("Invalid reflection handle");
        }
        if (value::isVoid(*slot))
        {
            *slot = createMirror(env, handle, typeIt->second);
        }
        return *slot;
    }

    value::Value ReflectionContext::mirrorOrNull(const std::shared_ptr<environment::Environment>& env,
                                                 const value::Value& id)
    {
        if (!value::isInt(id) || value::asInt(id) == 0)
        {
            return value::Value(nullptr);
        }
        return mirrorOf(env, value::asInt(id));
    }

    value::Value ReflectionContext::mirrorArray(const std::shared_ptr<environment::Environment>& env,
                                                const value::Value& ids, HandleType kind)
    {
        auto source = value::isNativeArray(ids) ? value::asNativeArray(ids) : nullptr;
        const size_t count = source ? source->size() : 0;
        // Heterogeneous storage (no ClassDefinition): an SoA object array
        // would rebuild the elements on read and lose their identity.
        auto result = std::make_shared<value::NativeArray>(count, value::ValueType::OBJECT,
                                                           MirrorFactory::className(kind));
        for (size_t i = 0; i < count; ++i)
        {
            result->set(static_cast<int>(i), mirrorOf(env, value::asInt(source->get(i))));
        }
        return result;
    }

    ReflectionContext::MirrorRef ReflectionContext::resolveMirror(const std::shared_ptr<environment::Environment>& env,
                                                                  const value::Value& object, HandleType kind)
    {
        const std::string kindName = MirrorFactory::className(kind);
        const auto* raw = value::isAnyObject(object) ? value::asObjectInstanceRaw(object) : nullptr;
        const auto* objectClass = raw ? raw->getClassDefinitionRaw() : nullptr;
        if (!objectClass || objectClass->getName() != kindName)
        {
            ReflectionErrors::raise(env, Kind::IllegalArgument, "Expected a " + kindName + " mirror");
        }
        // The id, read through the object's own class: a mirror kept across a
        // rebuild belongs to an earlier load of the library and must still
        // fail with the stale-handle error.
        const value::Value& id = raw->getFieldByIndex(objectClass->getFieldIndex(constants::stdlib::reflect::NATIVE_HANDLE));
        const int64_t handle = value::isInt(id) ? value::asInt(id) : 0;
        auto typeIt = handleTypeMap.find(handle);
        if (typeIt == handleTypeMap.end() || typeIt->second != kind)
        {
            throwIfStale(handle);
            raiseForged(env, kindName);
        }
        const value::Value* canonical = mirrorSlot(handle, kind);
        if (!canonical || value::isVoid(*canonical) || value::asObjectInstanceRaw(*canonical) != raw)
        {
            raiseForged(env, kindName);
        }
        // The object is the canonical one, so the factory built it and its
        // layout is cached.
        const MirrorLayout* layout = mirrorFactory.cachedLayout(kind);
        bool accessible = false;
        if (layout && layout->accessible != SIZE_MAX)
        {
            const value::Value& flag = raw->getFieldByIndex(layout->accessible);
            accessible = value::isBool(flag) && value::asBool(flag);
        }
        return MirrorRef{handle, accessible};
    }

    void ReflectionContext::raiseForged(const std::shared_ptr<environment::Environment>& env, const std::string& kindName)
    {
        ReflectionErrors::raise(env, Kind::IllegalArgument,
                                "Forged reflection mirror: this " + kindName + " was not created by reflection");
    }

    void ReflectionContext::dropMirrors()
    {
        classMirrors.clear();
        libraryMirrors.clear();  // MYT-556
        members.clearMirrors();
        for (auto& [handle, info] : annotationHandles)
        {
            info.mirror = value::Value();
            info.object = value::Value();
        }
    }
}
