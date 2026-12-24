#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "../errors/AbstractClassException.hpp"

namespace runtimeTypes::klass
{
    class ClassDefinition;
}

namespace analysis
{
    /// A concrete class owes an implementation of every abstract method of its
    /// ancestors. Shared by the compiler, which has the parents linked, and the
    /// language server, which finds them by name.
    class AbstractMethodCheck
    {
    public:
        /// The class first, then its ancestors, nearest first.
        using ClassChain = std::vector<std::shared_ptr<const runtimeTypes::klass::ClassDefinition>>;

        /// The error to report at the class, if it leaves a method out.
        static std::optional<errors::AbstractClassException> check(const ClassChain& chain,
                                                                   const errors::SourceLocation& location);

    private:
        static std::vector<std::string> unimplementedMethods(const ClassChain& chain);
    };
}
