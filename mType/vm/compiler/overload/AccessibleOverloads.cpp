#include "AccessibleOverloads.hpp"
#include "../types/SupertypeProjector.hpp"
#include "../../../ast/AccessRule.hpp"

#include <algorithm>
#include <iterator>

namespace vm::compiler::overload
{
    using runtimeTypes::klass::ClassDefinition;
    using runtimeTypes::klass::MethodDefinition;

    namespace
    {
        bool declares(const ClassDefinition& owner, const std::shared_ptr<MethodDefinition>& method)
        {
            const auto own = method->isStatic() ? owner.getAllStaticMethodOverloads(method->getName())
                                                : owner.getAllInstanceMethodOverloads(method->getName());
            return std::find(own.begin(), own.end(), method) != own.end();
        }
    }

    AccessibleOverloads::AccessibleOverloads(const environment::Environment& environment,
                                             const std::string& callerClass)
        : environment(environment), callerClass(callerClass)
    {
    }

    bool AccessibleOverloads::allows(ast::AccessModifier access, const std::string& declaringClass) const
    {
        // By the names of the parents: the language server does not link the
        // definitions of classes to each other.
        const bool isSubclass = access == ast::AccessModifier::PROTECTED && !callerClass.empty() &&
                                types::SupertypeProjector(environment).farthest(callerClass, declaringClass);
        return ast::isAccessAllowed(access, callerClass == declaringClass, isSubclass);
    }

    AccessibleOverloads::Constructors AccessibleOverloads::among(const Constructors& constructors,
                                                                 const std::string& className) const
    {
        Constructors accessible;
        std::copy_if(constructors.begin(), constructors.end(), std::back_inserter(accessible),
                     [&](const auto* constructor) { return allows(constructor->getAccessModifier(), className); });
        return accessible;
    }

    bool AccessibleOverloads::allows(const std::shared_ptr<MethodDefinition>& method,
                                     const std::shared_ptr<ClassDefinition>& receiver) const
    {
        const auto access = method->getAccessModifier();
        // An abstract method, private when it names no access, waits for a body.
        if (access == ast::AccessModifier::PUBLIC || method->isAbstract())
        {
            return true;
        }
        auto owner = receiver;
        while (owner && !declares(*owner, method))
        {
            owner = owner->getParentClass();
        }
        // A class may call its protected method on an object whose class overrides it (MYT-623).
        return !owner || allows(access, owner->getName()) ||
               (access == ast::AccessModifier::PROTECTED && owner->isSubclassOf(callerClass));
    }

    AccessibleOverloads::Overloads AccessibleOverloads::forCall(
        const Overloads& overloads, const std::shared_ptr<ClassDefinition>& receiver, const Fits& fits) const
    {
        Overloads accessible;
        std::copy_if(overloads.begin(), overloads.end(), std::back_inserter(accessible),
                     [&](const auto& method) { return allows(method, receiver); });
        if (accessible.empty() || accessible.size() == overloads.size())
        {
            return overloads;
        }
        return fits(accessible) || !fits(overloads) ? accessible : overloads;
    }
}
