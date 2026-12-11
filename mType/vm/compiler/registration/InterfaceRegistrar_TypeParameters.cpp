#include "InterfaceRegistrar.hpp"
#include <cstddef>
#include <string>
#include "../../../errors/TypeException.hpp"

// MYT-630: the implements-check matches a method's own type parameters by
// position. An implementation may name them differently from the interface
// (`<A> isA` for `<T> isA`, `<V, K>` for `<K, V>`); it compared the type
// texts by name and rejected `<A> m(A x)` for `<T> m(T x)`. The run time binds
// explicit type arguments of such a call by position too
// (utils::bindPositionalTypeArgs).

namespace vm::compiler::registration
{
    InterfaceRegistrar::TypeParameterMatch InterfaceRegistrar::matchTypeParameters(
        const ClassDefPtr& classDef,
        const RequiredInterface& required,
        const runtimeTypes::klass::MethodSignature& signature,
        const ImplementingMethod& impl,
        const std::string& suffix,
        const ast::SourceLocation& location
    ) const
    {
        TypeParameterMatch match{required.substitutions, {}, required.substitutions};
        if (!impl.method->hasKnownTypeParameterNames()) {
            return match;  // loaded from metadata: by name, as before
        }
        const auto& interfaceParameters = signature.genericParameters;
        const auto& implParameters = impl.method->getGenericTypeParameters();
        if (implParameters.size() != interfaceParameters.size()) {
            throw errors::TypeException(
                "Method '" + signature.name + "' in class '" + classDef->getName() + "' declares " +
                std::to_string(implParameters.size()) + " type parameter(s) but interface '" +
                required.displayName + "' requires " + std::to_string(interfaceParameters.size()) + suffix,
                location
            );
        }
        for (size_t i = 0; i < interfaceParameters.size(); ++i) {
            // Not an identifier, so no type in either scope can be named so.
            const std::string placeholder = "#" + std::to_string(i);
            match.interfaceCompared[interfaceParameters[i].name] = placeholder;
            match.interfaceShown[interfaceParameters[i].name] = implParameters[i].name;
            match.implCompared[implParameters[i].name] = placeholder;
        }
        return match;
    }

    std::string InterfaceRegistrar::interfaceTypeCompared(const std::string& typeText,
                                                          const TypeParameterMatch& match) const
    {
        return resolveGenericType(typeText, match.interfaceCompared);
    }

    std::string InterfaceRegistrar::interfaceTypeShown(const std::string& typeText,
                                                       const TypeParameterMatch& match) const
    {
        return resolveGenericType(typeText, match.interfaceShown);
    }

    std::string InterfaceRegistrar::implTypeCompared(const ImplementingMethod& impl, const std::string& typeText,
                                                     const TypeParameterMatch& match) const
    {
        // The method's own parameters first: toClassScope maps the declaring
        // class's parameters, which a method parameter may not shadow.
        return toClassScope(impl, match.implCompared.empty() ? typeText
                                                             : resolveGenericType(typeText, match.implCompared));
    }
}
