#include "TypeMirrorFactory.hpp"
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <vector>
#include "ReflectionContext.hpp"
#include "ReflectionErrors.hpp"
#include "TypeNameResolver.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassRegistry.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../types/ReifiedTypeRegistry.hpp"
#include "../../types/TypeConversionUtils.hpp"

namespace reflection
{
    namespace
    {
        using EnvPtr = std::shared_ptr<environment::Environment>;

        ::types::UnifiedTypePtr intern(const ::types::UnifiedTypePtr& type, const EnvPtr& env)
        {
            return env->getClassRegistry()->getReifiedTypeRegistry()->intern(type);
        }

        // The type-parameter handle of `params[i]` named `name`, or 0.
        int64_t declaredParameter(ReflectionContext& context, const std::vector<ast::GenericTypeParameter>& params,
                                  const std::string& name, TypeParameterSpec spec)
        {
            for (size_t i = 0; i < params.size(); ++i)
            {
                if (params[i].name != name) continue;
                spec.index = i;
                spec.name = name;
                spec.bounds = params[i].constraints;
                return context.getOrCreateTypeParameterHandle(spec);
            }
            return 0;
        }

        // The type parameters of the class or interface behind `ownerHandle`
        // (an open or closed handle), with what identifies them.
        const std::vector<ast::GenericTypeParameter>* ownerParameters(ReflectionContext& context, int64_t ownerHandle,
                                                                       TypeParameterSpec& spec)
        {
            if (auto classDef = context.getClass(ownerHandle))
            {
                spec.declarer = classDef.get();
                spec.declarerHandle = context.getOrCreateClassHandle(classDef);
                spec.ownerHandle = spec.declarerHandle;
                return &classDef->getGenericParameters();
            }
            if (auto iface = context.getInterface(ownerHandle))
            {
                spec.declarer = iface.get();
                spec.declarerHandle = context.getOrCreateInterfaceHandle(iface);
                spec.ownerHandle = spec.declarerHandle;
                spec.iface = iface;
                return &iface->getGenericParameters();
            }
            // MYT-653: the built-in Promise declares one T, unbounded; open and
            // closed Promises share it.
            if (const TypeMirrorRecord* record = context.typeMirror(ownerHandle);
                record && record->kind == TypeMirrorKind::Promise)
            {
                static const std::vector<ast::GenericTypeParameter> promiseParameters{ast::GenericTypeParameter("T")};
                spec.declarer = &promiseParameters;
                spec.declarerHandle = record->openHandle;
                spec.ownerHandle = record->openHandle;
                return &promiseParameters;
            }
            return nullptr;
        }
    }

    int64_t TypeMirrorFactory::handleFor(ReflectionContext& context, const ::types::UnifiedTypePtr& type,
                                         const EnvPtr& env, const TypeScope* scope)
    {
        if (!type)
        {
            throw errors::RuntimeException("Invalid null type in reflection");
        }
        if (type->isArray())
        {
            return context.getOrCreateArrayClassHandle(intern(type, env));
        }
        if (type->isPrimitive() || type->isVoid())
        {
            return context.getOrCreatePrimitiveHandle(type, type->isVoid() ? "void" : type->getName());
        }
        if (type->isLambda())
        {
            return context.getOrCreatePrimitiveHandle(type, "lambda");
        }
        const std::string& name = type->getName();
        if (scope && !type->isParameterized())
        {
            if (const int64_t parameter = typeParameterIn(context, name, *scope)) return parameter;
        }
        if (auto classDef = env->findClass(name))
        {
            return type->isParameterized() ? context.getOrCreateClosedClassHandle(classDef, intern(type, env))
                                           : context.getOrCreateClassHandle(classDef);
        }
        if (auto iface = env->findInterface(name))
        {
            return type->isParameterized() ? context.getOrCreateClosedInterfaceHandle(iface, intern(type, env))
                                           : context.getOrCreateInterfaceHandle(iface);
        }
        // MYT-653: the built-in Promise<T> of an async method has no class or
        // interface behind it (one the program declares wins above). Rebuilt
        // from the name and arguments, so a nullable spelling maps to the same
        // mirror.
        if (name == BUILTIN_PROMISE_NAME)
        {
            return context.getOrCreatePromiseHandle(
                intern(::types::UnifiedType::classType(name, type->getTypeArguments()), env));
        }
        ReflectionErrors::raise(env, ReflectionErrors::Kind::ClassNotFound, "Class not found: " + name);
    }

    int64_t TypeMirrorFactory::forName(ReflectionContext& context, const EnvPtr& env, const std::string& typeName)
    {
        // The common case — getClass() (ScriptAPI::classOf) and forName("Shape"):
        // a plain class name skips parsing and interning, as the resolver before
        // MYT-544 did (reflection_getclass_hot). The resolver gives the same
        // handle: it too answers the primitive names first, then a class.
        const bool plain = !typeName.empty() &&
                           std::all_of(typeName.begin(), typeName.end(), [](unsigned char c) {
                               return std::isalnum(c) || c == '_';
                           });
        if (plain && !TypeNameResolver::isPrimitiveName(typeName))
        {
            if (auto classDef = env->findClass(typeName)) return context.getOrCreateClassHandle(classDef);
        }
        return handleFor(context, TypeNameResolver::resolve(typeName, env), env);
    }

    int64_t TypeMirrorFactory::objectHandle(ReflectionContext& context, const EnvPtr& env)
    {
        auto objectClass = env ? env->findClass("Object") : nullptr;
        return objectClass ? context.getOrCreateClassHandle(objectClass) : 0;
    }

    int64_t TypeMirrorFactory::typeParameterIn(ReflectionContext& context, const std::string& name,
                                               const TypeScope& scope)
    {
        TypeParameterSpec ownerSpec;
        const auto* ownerParams = scope.ownerHandle ? ownerParameters(context, scope.ownerHandle, ownerSpec) : nullptr;
        if (scope.method)
        {
            TypeParameterSpec methodSpec;
            methodSpec.declarer = scope.method;
            methodSpec.declarerHandle = scope.methodHandle;
            methodSpec.ownerHandle = ownerSpec.ownerHandle;
            methodSpec.iface = ownerSpec.iface;
            if (const int64_t found = declaredParameter(context, scope.method->getGenericTypeParameters(), name,
                                                        methodSpec))
            {
                return found;
            }
        }
        return ownerParams ? declaredParameter(context, *ownerParams, name, ownerSpec) : 0;
    }

    std::vector<int64_t> TypeMirrorFactory::typeParametersOf(ReflectionContext& context, int64_t ownerHandle)
    {
        TypeParameterSpec spec;
        std::vector<int64_t> handles;
        const auto* params = ownerParameters(context, ownerHandle, spec);
        if (!params) return handles;
        for (const auto& param : *params)
        {
            handles.push_back(declaredParameter(context, *params, param.name, spec));
        }
        return handles;
    }

    namespace
    {
        // Whether `bound` mentions a type parameter of `scope` as a whole
        // identifier ("Comparable<T>" mentions T, "Tree" does not).
        bool mentionsParameter(ReflectionContext& context, const std::string& bound, const TypeScope& scope)
        {
            std::string token;
            for (size_t i = 0; i <= bound.size(); ++i)
            {
                const char c = i < bound.size() ? bound[i] : ' ';
                if (std::isalnum(static_cast<unsigned char>(c)) || c == '_')
                {
                    token += c;
                    continue;
                }
                if (!token.empty() && TypeMirrorFactory::typeParameterIn(context, token, scope)) return true;
                token.clear();
            }
            return false;
        }

        // The scope a type parameter's bounds are read in: its method's and
        // its owner's type parameters.
        TypeScope scopeOf(ReflectionContext& context, const TypeMirrorRecord& record)
        {
            TypeScope scope;
            scope.ownerHandle = record.ownerHandle;
            if (record.declarerHandle != record.ownerHandle)
            {
                if (const auto* info = context.getMethodInfo(record.declarerHandle))
                {
                    scope.method = info->method.get();
                    scope.methodHandle = record.declarerHandle;
                }
            }
            return scope;
        }
    }

    std::vector<int64_t> TypeMirrorFactory::boundsOf(ReflectionContext& context, int64_t typeParameter,
                                                     const EnvPtr& env)
    {
        const TypeMirrorRecord* record = context.typeMirror(typeParameter);
        if (!record || record->kind != TypeMirrorKind::TypeParameter)
        {
            return {};
        }
        const std::vector<std::string> bounds = record->bounds;  // the record may move as handles are made
        const TypeScope scope = scopeOf(context, *record);
        std::vector<int64_t> handles;
        for (const auto& bound : bounds)
        {
            const int64_t named = typeParameterIn(context, bound, scope);
            if (named)
            {
                handles.push_back(named);
            }
            else if (mentionsParameter(context, bound, scope))
            {
                handles.push_back(forName(context, env, ::types::TypeConversionUtils::extractBaseTypeName(bound)));
            }
            else
            {
                handles.push_back(forName(context, env, bound));
            }
        }
        if (handles.empty())
        {
            if (const int64_t object = objectHandle(context, env)) handles.push_back(object);
        }
        return handles;
    }
}
