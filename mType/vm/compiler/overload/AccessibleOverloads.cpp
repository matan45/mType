#include "AccessibleOverloads.hpp"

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
        if (access == ast::AccessModifier::PUBLIC || callerClass == declaringClass)
        {
            return true;
        }
        const auto caller = access == ast::AccessModifier::PROTECTED ? environment.findClass(callerClass) : nullptr;
        return caller && caller->isSubclassOf(declaringClass);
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
