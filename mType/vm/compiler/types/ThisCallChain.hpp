#pragma once
#include <string>
#include <unordered_map>
#include "../../../errors/SourceLocation.hpp"

namespace vm::compiler::types
{
    /**
     * Which constructor of its class each constructor calls by `this(...)`. A
     * call that comes back to the constructor it started in never ends. Shared
     * by the compiler and the language server.
     */
    class ThisCallChain
    {
    public:
        // `this(...)` in the constructor `caller` of `className` runs `called`,
        // both by their link names (registration::MemberLinkName). Throws a
        // TypeException when that closes a circle.
        void add(const std::string& caller, const std::string& called, const std::string& className,
                 const errors::SourceLocation& location);

    private:
        std::unordered_map<std::string, std::string> calledBy;
    };
}
