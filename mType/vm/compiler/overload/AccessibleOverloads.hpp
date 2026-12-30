#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "../../../ast/AccessModifier.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"

namespace vm::compiler::overload
{
    /**
     * MYT-750: a call chooses among the methods and constructors that the code
     * it is written in may call. The others count only when none of these takes
     * the arguments: the call is then refused for the access.
     */
    class AccessibleOverloads
    {
    public:
        using Overloads = std::vector<std::shared_ptr<runtimeTypes::klass::MethodDefinition>>;
        using Constructors = std::vector<const runtimeTypes::klass::ConstructorDefinition*>;
        // Whether one of the overloads takes the arguments of the call.
        using Fits = std::function<bool(const Overloads&)>;

        // `callerClass` is the class the call is written in, "" outside of one.
        AccessibleOverloads(const environment::Environment& environment, const std::string& callerClass);

        // Whether a member of `declaringClass` with this access may be called.
        [[nodiscard]] bool allows(ast::AccessModifier access, const std::string& declaringClass) const;

        // Those of the constructors of `className` that may be called.
        [[nodiscard]] Constructors among(const Constructors& constructors, const std::string& className) const;

        // The overloads a call on `receiver`, which declares or inherits them, chooses among.
        [[nodiscard]] Overloads forCall(const Overloads& overloads,
                                        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& receiver,
                                        const Fits& fits) const;

    private:
        const environment::Environment& environment;
        const std::string& callerClass;

        [[nodiscard]] bool allows(const std::shared_ptr<runtimeTypes::klass::MethodDefinition>& method,
                                  const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& receiver) const;
    };
}
