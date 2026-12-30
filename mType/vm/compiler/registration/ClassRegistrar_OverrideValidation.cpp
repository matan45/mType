#include "ClassRegistrar.hpp"
#include "../../../constants/StdlibContract.hpp"
#include "OverrideMatcher.hpp"
#include "../../../errors/InheritanceException.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"

namespace vm::compiler::registration
{
    namespace
    {
        // One method of the checked class and the inherited method it is
        // checked against. Each check below throws at the offending method.
        struct OverrideCheck
        {
            const std::string& className;
            const OverrideMatcher::MethodDefPtr& method;
            const OverrideMatcher::Inherited& inherited;

            [[noreturn]] void fail(const std::string& message) const
            {
                throw errors::InheritanceException(message, className, inherited.owner->getName(),
                                                   method->getName(), method->getSourceLocation());
            }
        };

        [[noreturn]] void failInvariance(const OverrideCheck& check)
        {
            check.fail(
                "Method parameter type invariance violation in class '" + check.className +
                "': method '" + check.method->getName() + "' has the same number of parameters as a parent method in '" +
                check.inherited.owner->getName() + "' but with different parameter types, and the parent method is not being overridden. " +
                "This appears to be a failed override attempt. Method parameters are invariant and must match exactly when overriding.");
        }

        void validateFinal(const OverrideCheck& check)
        {
            if (check.inherited.method->isFinal())
            {
                check.fail("Cannot override final method '" + check.method->getName() + "' from class '" +
                           check.inherited.owner->getName() + "' in class '" + check.className + "'");
            }
        }

        void validateAccessNarrowing(const OverrideCheck& check)
        {
            const ast::AccessModifier childAccess = check.method->getAccessModifier();
            const ast::AccessModifier parentAccess = check.inherited.method->getAccessModifier();
            const bool narrowing =
                (parentAccess == ast::AccessModifier::PUBLIC && childAccess != ast::AccessModifier::PUBLIC) ||
                (parentAccess == ast::AccessModifier::PROTECTED && childAccess == ast::AccessModifier::PRIVATE);
            if (narrowing)
            {
                check.fail("Method override access modifier narrowing in class '" + check.className +
                           "': method '" + check.method->getName() + "' cannot narrow access from '" +
                           ast::accessModifierToString(parentAccess) + "' to '" +
                           ast::accessModifierToString(childAccess) + "'");
            }
        }

        // MYT-630: explicit type arguments of a call bind by position to the
        // method that runs, so an override declares as many type parameters
        // as the method it overrides (methods loaded from old metadata record
        // none and are not checked).
        void validateTypeParameterCount(const OverrideCheck& check)
        {
            const auto& parentMethod = check.inherited.method;
            const size_t childCount = check.method->getGenericTypeParameters().size();
            const size_t parentCount = parentMethod->getGenericTypeParameters().size();
            if (check.method->hasKnownTypeParameterNames() && parentMethod->hasKnownTypeParameterNames() &&
                childCount != parentCount)
            {
                check.fail("Method override type parameter mismatch in class '" + check.className +
                           "': method '" + check.method->getName() + "' declares " + std::to_string(childCount) +
                           " type parameter(s) but the method it overrides in '" + check.inherited.owner->getName() +
                           "' declares " + std::to_string(parentCount));
            }
        }

        // A call would run one or the other by how it is written
        // (`Sub::m()`, `sub.m()`, `base.m()`), not by the object.
        void validateNoStaticConflict(const std::string& className, const OverrideMatcher::MethodDefPtr& method,
                                      const OverrideMatcher& matcher)
        {
            // Built into the compiler (MYT-718): a static one hides nothing.
            if (method->getName() == constants::stdlib::reflect::GET_CLASS) return;
            if (const auto inherited = matcher.findStaticConflict(method))
            {
                const std::string own = method->isStatic() ? "Static" : "Instance";
                const std::string other = method->isStatic() ? "instance" : "static";
                OverrideCheck{className, method, *inherited}.fail(
                    own + " method '" + method->getName() + "' in class '" + className + "' cannot replace the " +
                    other + " method of '" + inherited->owner->getName() + "' with the same parameters");
            }
        }

        void validateReturnType(const OverrideCheck& check, const OverrideMatcher& matcher)
        {
            if (!matcher.returnTypeFits(check.method, check.inherited))
            {
                check.fail("Method override return type mismatch in class '" + check.className +
                           "': method '" + check.method->getName() + "' has return type '" +
                           OverrideMatcher::returnTypeShown(check.method) + "' but parent method has return type '" +
                           OverrideMatcher::returnTypeShown(check.inherited.method, check.inherited.bindings) + "'");
            }
        }
    }

    void ClassRegistrar::validateMethodOverrides(
        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& childClass) const
    {
        const OverrideMatcher matcher(environment, childClass);
        const std::string& className = childClass->getName();
        const auto objectClass = environment->findClass("Object");

        for (const auto& [methodName, overloads] : childClass->getInstanceMethods())
        {
            // Object's methods (toString/equals/hashCode) intentionally allow
            // typed overloads: `equals(Point other)` beside `equals(Object?)`.
            const bool isObjectMethod =
                objectClass && !objectClass->getAllInstanceMethodOverloads(methodName).empty();
            for (const auto& method : overloads)
            {
                validateNoStaticConflict(className, method, matcher);
                if (const auto overridden = matcher.findOverridden(method))
                {
                    const OverrideCheck check{className, method, *overridden};
                    validateFinal(check);
                    validateAccessNarrowing(check);
                    validateTypeParameterCount(check);
                    validateReturnType(check, matcher);
                }
                else if (!isObjectMethod)
                {
                    // Same name and parameter count, other types, and the
                    // parent's method left as it is: a failed override, not a
                    // new overload.
                    if (const auto missed = matcher.findNotOverridden(method))
                    {
                        failInvariance({className, method, *missed});
                    }
                }
            }
        }
        for (const auto& [methodName, overloads] : childClass->getStaticMethods())
        {
            for (const auto& method : overloads)
            {
                validateNoStaticConflict(className, method, matcher);
            }
        }
    }
}
