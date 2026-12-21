#include "ReflectionTypeMirror.hpp"
#include "core/ReflectionContext.hpp"
#include "core/ReflectionErrors.hpp"
#include "core/TypeMirrorFactory.hpp"
#include "../errors/RuntimeException.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ValueShim.hpp"

namespace reflection::type_mirror
{
    namespace
    {
        std::string rawNameOf(const ::types::UnifiedTypePtr& type)
        {
            if (type->isArray()) return rawNameOf(type->getElementType()) + "[]";
            return type->getName();
        }
    }

    const TypeMirrorRecord& recordOf(ReflectionContext& context, int64_t handle)
    {
        if (const TypeMirrorRecord* record = context.typeMirror(handle))
        {
            return *record;
        }
        throw errors::RuntimeException("Invalid class handle");
    }

    int modifiers(ReflectionContext& context, int64_t handle)
    {
        switch (recordOf(context, handle).kind)
        {
        case TypeMirrorKind::Array:
        case TypeMirrorKind::Primitive:
            return PUBLIC | FINAL | ABSTRACT;
        case TypeMirrorKind::Interface:
        {
            auto iface = context.getInterface(handle);
            return PUBLIC | ABSTRACT | INTERFACE | (iface && iface->isFinal() ? FINAL : 0);
        }
        case TypeMirrorKind::TypeParameter:
            return 0;
        case TypeMirrorKind::Promise:
            return PUBLIC | FINAL;  // MYT-653
        }
        return 0;
    }

    std::string rawName(ReflectionContext& context, int64_t handle)
    {
        const TypeMirrorRecord& record = recordOf(context, handle);
        if (record.kind == TypeMirrorKind::Array || record.kind == TypeMirrorKind::Interface ||
            record.kind == TypeMirrorKind::Promise)
        {
            return rawNameOf(record.type);
        }
        return record.name;
    }

    int64_t superclass(ReflectionContext& context, int64_t handle, const std::shared_ptr<environment::Environment>& env)
    {
        // MYT-653: a Promise, like an array, is an Object.
        const TypeMirrorKind kind = recordOf(context, handle).kind;
        return kind == TypeMirrorKind::Array || kind == TypeMirrorKind::Promise
                   ? TypeMirrorFactory::objectHandle(context, env)
                   : 0;
    }

    std::vector<std::string> interfaceNames(ReflectionContext& context, int64_t handle)
    {
        recordOf(context, handle);
        auto iface = context.getInterface(handle);
        return iface ? iface->getExtendedInterfaces() : std::vector<std::string>{};
    }

    std::vector<std::string> typeParameterNames(ReflectionContext& context, int64_t handle)
    {
        if (recordOf(context, handle).kind == TypeMirrorKind::Promise)
        {
            return {"T"};  // MYT-653: Promise<T>
        }
        std::vector<std::string> names;
        if (auto iface = context.getInterface(handle))
        {
            for (const auto& param : iface->getGenericParameters()) names.push_back(param.name);
        }
        return names;
    }

    bool isGeneric(ReflectionContext& context, int64_t handle)
    {
        if (recordOf(context, handle).kind == TypeMirrorKind::Promise)
        {
            return true;  // MYT-653: Promise<T>
        }
        auto iface = context.getInterface(handle);
        return iface && iface->isGeneric();
    }

    std::vector<int64_t> typeArguments(ReflectionContext& context, int64_t handle,
                                       const std::shared_ptr<environment::Environment>& env)
    {
        std::vector<int64_t> handles;
        const TypeMirrorRecord& record = recordOf(context, handle);
        if (record.kind != TypeMirrorKind::Interface && record.kind != TypeMirrorKind::Promise) return handles;
        const std::vector<::types::UnifiedTypePtr> arguments = record.type->getTypeArguments();  // record may move
        for (const auto& argument : arguments)
        {
            handles.push_back(TypeMirrorFactory::handleFor(context, argument, env));
        }
        return handles;
    }

    bool isClosed(ReflectionContext& context, int64_t handle)
    {
        const TypeMirrorRecord& record = recordOf(context, handle);
        return (record.kind == TypeMirrorKind::Interface || record.kind == TypeMirrorKind::Promise) &&
               record.type->isParameterized();
    }

    std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>> annotations(ReflectionContext& context,
                                                                                       int64_t handle)
    {
        recordOf(context, handle);
        auto iface = context.getInterface(handle);
        return iface ? iface->getAnnotations() : std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>{};
    }

    int64_t componentType(ReflectionContext& context, int64_t handle, const std::shared_ptr<environment::Environment>& env)
    {
        const TypeMirrorRecord& record = recordOf(context, handle);
        if (record.kind != TypeMirrorKind::Array) return 0;
        const auto element = record.type->getElementType();
        return TypeMirrorFactory::handleFor(context, element, env);
    }

    bool isLambda(const TypeMirrorRecord& record)
    {
        return record.kind == TypeMirrorKind::Primitive && record.type && record.type->isLambda();
    }

    std::string kindName(ReflectionContext& context, int64_t handle)
    {
        const TypeMirrorRecord& record = recordOf(context, handle);
        switch (record.kind)
        {
        case TypeMirrorKind::Array: return "array class";
        case TypeMirrorKind::Interface: return "interface";
        case TypeMirrorKind::Primitive: return isLambda(record) ? "lambda type" : "primitive type";
        case TypeMirrorKind::TypeParameter: return "type parameter";
        case TypeMirrorKind::Promise: return "promise type";
        }
        return "type";
    }

    void rejectInstantiation(ReflectionContext& context, int64_t handle,
                             const std::shared_ptr<environment::Environment>& env)
    {
        ReflectionErrors::raise(env, ReflectionErrors::Kind::Instantiation,
                                "Cannot instantiate " + kindName(context, handle) + ": " +
                                    context.canonicalClassName(handle));
    }

    value::Value stringArray(const std::vector<std::string>& strings)
    {
        auto result = std::make_shared<value::NativeArray>(strings.size(), value::ValueType::STRING);
        for (size_t i = 0; i < strings.size(); ++i)
        {
            result->set(static_cast<int>(i), strings[i]);
        }
        return result;
    }
}
