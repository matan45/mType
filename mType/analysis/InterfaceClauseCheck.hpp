#pragma once

#include <optional>
#include "AbstractMethodCheck.hpp"
#include "../errors/TypeException.hpp"

namespace environment { class Environment; }
namespace runtimeTypes::klass { class InterfaceDefinition; }

namespace analysis
{
    /// MYT-750: what an `implements` or `extends` clause may not combine.
    /// Shared by the compiler and the language server, as AbstractMethodCheck is.
    class InterfaceClauseCheck
    {
    public:
        /// A class implements an interface with one list of type arguments. One
        /// method would have to answer for Sink<A> and for Sink<P>.
        static std::optional<errors::TypeException> implementsOnce(const environment::Environment& environment,
                                                                   const AbstractMethodCheck::ClassChain& chain,
                                                                   const errors::SourceLocation& location);

        /// An interface inherits one method for a name and a number of
        /// parameters: a call through it is resolved by the two.
        static std::optional<errors::TypeException> oneMethodPerCount(
            const environment::Environment& environment, const runtimeTypes::klass::InterfaceDefinition& definition,
            const errors::SourceLocation& location);
    };
}
