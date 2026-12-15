#include "MirrorFactory.hpp"
#include "ReflectionErrors.hpp"
#include "DefaultedInstance.hpp"
#include "../../constants/StdlibContract.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../value/ObjectInstance.hpp"

namespace reflection
{
    namespace reflect = constants::stdlib::reflect;

    namespace
    {
        bool isMember(HandleType kind)
        {
            return kind == HandleType::FIELD || kind == HandleType::METHOD || kind == HandleType::CONSTRUCTOR;
        }

        size_t requireSlot(const runtimeTypes::klass::ClassDefinition& classDef, const char* field)
        {
            const size_t slot = classDef.getFieldIndex(field);
            if (slot == SIZE_MAX)
            {
                throw errors::RuntimeException("reflection library class '" + classDef.getName() +
                                               "' does not match this engine: no field '" + field + "'");
            }
            return slot;
        }
    }

    const char* MirrorFactory::className(HandleType kind)
    {
        switch (kind)
        {
            case HandleType::CLASS: return reflect::CLASS;
            case HandleType::FIELD: return reflect::FIELD;
            case HandleType::METHOD: return reflect::METHOD;
            case HandleType::CONSTRUCTOR: return reflect::CONSTRUCTOR;
            case HandleType::ANNOTATION: return reflect::ANNOTATION;
        }
        return reflect::CLASS;
    }

    MirrorLayout MirrorFactory::resolve(const std::shared_ptr<environment::Environment>& env, HandleType kind)
    {
        const char* name = className(kind);
        auto classDef = env ? env->findClass(name) : nullptr;
        if (!classDef)
        {
            // MYT-547: catchable (UnsupportedOperationException, or the
            // nearest loaded ancestor), naming the import that is missing.
            // getClass() reaches here without any reflection import when the
            // compiler could not see it (a reflective call, older bytecode).
            ReflectionErrors::raise(env, ReflectionErrors::Kind::UnsupportedOperation,
                                    std::string("reflection library class '") + name +
                                        "' is not loaded: import lib/reflect/Class.mt");
        }
        MirrorLayout layout;
        layout.classDef = classDef;
        layout.nativeHandle = requireSlot(*classDef, reflect::NATIVE_HANDLE);
        if (kind == HandleType::CLASS)
        {
            layout.name = requireSlot(*classDef, reflect::CLASS_NAME);
        }
        if (kind == HandleType::FIELD || kind == HandleType::METHOD)
        {
            layout.name = requireSlot(*classDef, reflect::MEMBER_NAME);
        }
        if (isMember(kind))
        {
            layout.classHandle = requireSlot(*classDef, reflect::CLASS_HANDLE);
            layout.accessible = requireSlot(*classDef, reflect::ACCESSIBLE);
        }
        return layout;
    }

    const MirrorLayout& MirrorFactory::layout(const std::shared_ptr<environment::Environment>& env, HandleType kind)
    {
        MirrorLayout& cached = layouts[static_cast<size_t>(kind)];
        if (!cached.classDef)
        {
            cached = resolve(env, kind);
        }
        return cached;
    }

    const MirrorLayout* MirrorFactory::cachedLayout(HandleType kind) const
    {
        const MirrorLayout& cached = layouts[static_cast<size_t>(kind)];
        return cached.classDef ? &cached : nullptr;
    }

    value::Value MirrorFactory::create(const std::shared_ptr<environment::Environment>& env, HandleType kind,
                                       int64_t handle, const std::string& name, int64_t classHandle)
    {
        const MirrorLayout& mirrorLayout = layout(env, kind);
        auto instance = DefaultedInstance::create(mirrorLayout.classDef);
        instance->setFieldByIndex(mirrorLayout.nativeHandle, value::Value(handle));
        if (mirrorLayout.name != SIZE_MAX)
        {
            instance->setFieldByIndex(mirrorLayout.name, value::Value(name));
        }
        if (mirrorLayout.classHandle != SIZE_MAX)
        {
            instance->setFieldByIndex(mirrorLayout.classHandle, value::Value(classHandle));
        }
        return value::Value(instance);
    }

    bool MirrorFactory::isMirrorClass(const runtimeTypes::klass::ClassDefinition* classDef) const
    {
        for (const auto& cached : layouts)
        {
            if (cached.classDef && cached.classDef.get() == classDef) return true;
        }
        return false;
    }

    void MirrorFactory::invalidate()
    {
        layouts = {};
    }
}
