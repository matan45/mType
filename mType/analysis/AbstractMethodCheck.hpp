#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "../environment/registry/OverrideSignature.hpp"
#include "../errors/AbstractClassException.hpp"

namespace analysis
{
    /// A concrete class owes an implementation of every abstract method of its
    /// ancestors, each overload its own (OverrideSignature). Shared by the
    /// compiler, which has the parents linked, and the language server, which
    /// finds them by name.
    class AbstractMethodCheck
    {
    public:
        /// The checked class or an ancestor, and its type parameters as the
        /// checked class binds them.
        struct Level
        {
            std::shared_ptr<const runtimeTypes::klass::ClassDefinition> cls;
            runtimeTypes::klass::OverrideSignature::Bindings bindings;
        };

        /// The class first, then its ancestors, nearest first.
        using ClassChain = std::vector<Level>;

        /// Of a class whose parents are linked (the compiler's).
        static ClassChain linkedChain(const std::shared_ptr<const runtimeTypes::klass::ClassDefinition>& cls);

        /// The nearest method above the first class of `chain` that `method`,
        /// one of its own, overrides; null when it overrides none.
        static std::shared_ptr<runtimeTypes::klass::MethodDefinition> overridden(
            const ClassChain& chain, const runtimeTypes::klass::MethodDefinition& method);

        /// The error to report at the class, if it leaves a method out.
        static std::optional<errors::AbstractClassException> check(const ClassChain& chain,
                                                                   const errors::SourceLocation& location);
    };
}
