#include "ReflectionContext.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include "TypeMirrorFactory.hpp"
#include "TypeNameResolver.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/InterfaceDefinition.hpp"
#include "../../vm/compiler/types/SupertypeProjector.hpp"

// MYT-558: closed-generic member views. A member reached through Box<Int> is
// declared by Box<Int> and reports Int for T; one inherited through
// `Sub extends Base<String>` is declared by Base<String>.
namespace reflection
{
    namespace
    {
        using EnvPtr = std::shared_ptr<environment::Environment>;

        struct Declarer
        {
            std::string name;
            bool generic = false;
        };
    }

    int64_t ReflectionContext::memberView(const EnvPtr& env, int64_t queriedClass, int64_t openDeclaring, bool isStatic)
    {
        // Java: a static member is one member of the class, whatever the
        // parameterization it is reached through.
        if (isStatic || queriedClass == openDeclaring || queriedClass <= 0)
        {
            return openDeclaring;
        }
        const int64_t cached = members.cachedView(queriedClass, openDeclaring);
        if (cached != -1)
        {
            return cached;
        }
        const int64_t view = projectedView(env, queriedClass, openDeclaring);
        members.cacheView(queriedClass, openDeclaring, view);
        return view;
    }

    int64_t ReflectionContext::projectedView(const EnvPtr& env, int64_t queriedClass, int64_t openDeclaring)
    {
        Declarer declarer;
        if (auto classDef = getClass(openDeclaring))
        {
            declarer = Declarer{classDef->getName(), !classDef->getGenericParameters().empty()};
        }
        else if (auto iface = getInterface(openDeclaring))
        {
            declarer = Declarer{iface->getName(), !iface->getGenericParameters().empty()};
        }
        if (!declarer.generic || !env)
        {
            return openDeclaring;  // nothing to substitute
        }
        std::string source;
        if (auto classDef = getClass(queriedClass))
        {
            if (classDef == getClass(openDeclaring)) return queriedClass;  // a view of the declarer itself
            auto reified = getReifiedType(queriedClass);
            source = reified ? reified->toCanonicalString() : classDef->getName();
        }
        else if (const TypeMirrorRecord* record = typeMirror(queriedClass);
                 record && record->kind == TypeMirrorKind::Interface && record->type)
        {
            if (record->openHandle == openDeclaring) return queriedClass;
            source = record->type->toCanonicalString();
        }
        else
        {
            return openDeclaring;
        }
        // A raw step (an open generic type) projects to nothing: open view.
        const auto projected = vm::compiler::types::SupertypeProjector(*env).project(source, declarer.name);
        if (!projected)
        {
            return openDeclaring;
        }
        return TypeMirrorFactory::handleFor(*this, TypeNameResolver::resolve(*projected, env), env);
    }

    std::unordered_map<std::string, ::types::UnifiedTypePtr> ReflectionContext::typeArgumentsOf(int64_t viewHandle)
    {
        if (getReifiedType(viewHandle))
        {
            return typeSubstitutionOf(viewHandle);
        }
        std::unordered_map<std::string, ::types::UnifiedTypePtr> arguments;
        const TypeMirrorRecord* record = typeMirror(viewHandle);
        if (!record || record->kind != TypeMirrorKind::Interface || !record->type || !record->type->isParameterized())
        {
            return arguments;
        }
        auto iface = getInterface(viewHandle);
        if (!iface)
        {
            return arguments;
        }
        const auto& parameters = iface->getGenericParameters();
        const auto& values = record->type->getTypeArguments();
        for (size_t i = 0; i < parameters.size() && i < values.size(); ++i)
        {
            arguments[parameters[i].name] = values[i];
        }
        return arguments;
    }

    int64_t ReflectionContext::canonicalMethodId(const MethodMirror& method)
    {
        return internMethodOf(method.openDeclaringClass, method.openDeclaringClass, method.method, method.methodName);
    }
}
