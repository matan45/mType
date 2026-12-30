#pragma once

#include <optional>
#include "AbstractMethodCheck.hpp"
#include "../errors/InheritanceException.hpp"

namespace environment { class Environment; }
namespace runtimeTypes::klass
{
    class InterfaceDefinition;
    struct MethodSignature;
}

namespace analysis
{
    /// A method marked `@Override` needs one above it with the same name and
    /// parameter types, those that the `extends` or `implements` clause gives
    /// (MYT-750: an interface was asked for the number of parameters only).
    /// Shared by the compiler and the language server.
    class OverrideClaimCheck
    {
    public:
        /// `method` is declared by the first class of `chain`.
        static std::optional<errors::InheritanceException> ofMethod(const environment::Environment& environment,
                                                                    const AbstractMethodCheck::ClassChain& chain,
                                                                    const runtimeTypes::klass::MethodDefinition& method,
                                                                    const errors::SourceLocation& location);

        /// MYT-651: a method that an interface declares again.
        static std::optional<errors::InheritanceException> ofSignature(
            const environment::Environment& environment, const runtimeTypes::klass::InterfaceDefinition& definition,
            const runtimeTypes::klass::MethodSignature& signature, const errors::SourceLocation& location);
    };
}
