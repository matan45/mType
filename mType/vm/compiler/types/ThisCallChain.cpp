#include "ThisCallChain.hpp"
#include "../../../errors/TypeException.hpp"

namespace vm::compiler::types
{
    void ThisCallChain::add(const std::string& caller, const std::string& called, const std::string& className,
                            const errors::SourceLocation& location)
    {
        for (std::string next = called; next != caller;)
        {
            const auto found = calledBy.find(next);
            if (found == calledBy.end())
            {
                calledBy[caller] = called;
                return;
            }
            next = found->second;
        }
        throw errors::TypeException("'this(...)' never ends: this constructor of '" + className + "' calls itself",
                                    location);
    }
}
