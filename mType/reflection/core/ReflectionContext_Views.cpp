#include "ReflectionContext.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
#include "MemberTypes.hpp"
#include "TypeMirrorFactory.hpp"
#include "TypeNameResolver.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/InterfaceDefinition.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../vm/compiler/types/SupertypeProjector.hpp"

// MYT-558: closed-generic member views. A member reached through Box<Int> is
// declared by Box<Int> and reports Int for T; one inherited through
// `Sub extends Base<String>` is declared by Base<String>.
// MYT-656: an open generic receiver is read in its own type parameters, the
// rule getGenericSuperclass follows: `Sub2<T> extends Base<String>`'s members
// are declared by Base<String>; `Sub<T> extends Base<T>`'s by the open Base.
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

        // "Sub2<T>": a generic type spelled with its own type parameters.
        std::string ownParameterized(const std::string& name, const std::vector<ast::GenericTypeParameter>& parameters)
        {
            std::string text = name + "<";
            for (size_t i = 0; i < parameters.size(); ++i)
            {
                text += (i > 0 ? "," : "") + parameters[i].name;
            }
            return text + ">";
        }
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
        int64_t openReceiver = 0;  // MYT-656: an open generic receiver (its own handle)
        if (auto classDef = getClass(queriedClass))
        {
            if (classDef == getClass(openDeclaring)) return queriedClass;  // a view of the declarer itself
            auto reified = getReifiedType(queriedClass);
            source = reified ? reified->toCanonicalString() : classDef->getName();
            if (!reified && !classDef->getGenericParameters().empty())
            {
                source = ownParameterized(classDef->getName(), classDef->getGenericParameters());
                openReceiver = queriedClass;
            }
        }
        else if (const TypeMirrorRecord* record = typeMirror(queriedClass);
                 record && record->kind == TypeMirrorKind::Interface && record->type)
        {
            if (record->openHandle == openDeclaring) return queriedClass;
            source = record->type->toCanonicalString();
            auto iface = getInterface(queriedClass);
            if (!record->type->isParameterized() && iface && !iface->getGenericParameters().empty())
            {
                source = ownParameterized(iface->getName(), iface->getGenericParameters());
                openReceiver = record->openHandle;
            }
        }
        else
        {
            return openDeclaring;
        }
        auto projected = vm::compiler::types::SupertypeProjector(*env).project(source, declarer.name);
        if (!projected)
        {
            return openDeclaring;
        }
        // MYT-499: a Class carries no nullability: a view of Base<Apple?> is Base<Apple>.
        projected = ::types::TypeConversionUtils::eraseNullableArguments(*projected);
        if (openReceiver != 0)
        {
            // MYT-656: a projection that still names the receiver's type
            // parameters is erased (D2) to the open declarer.
            const int64_t view = MemberTypes::supertypeHandle(*this, *projected, openReceiver, env, nullptr);
            const TypeMirrorRecord* viewRecord = typeMirror(view);
            const bool closed = getReifiedType(view) != nullptr ||
                                (viewRecord && viewRecord->kind == TypeMirrorKind::Interface && viewRecord->type &&
                                 viewRecord->type->isParameterized());
            return closed ? view : openDeclaring;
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
