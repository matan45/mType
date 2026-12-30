#pragma once
#include <cstddef>
#include <string>
#include <string_view>
#include "../../errors/SourceLocation.hpp"

namespace vm::jit
{
    struct JitContext;

    /**
     * The class whose compiled code is running, for the access checks of
     * compiled code (JitFieldAccess, JitMethodAccess).
     */
    class JitCallerClass
    {
    public:
        // Inside a JIT-inlined callee body that is the callee's owner class,
        // not the outer function's.
        static std::string of(const JitContext& ctx);

        // Whether that is `className`, without a copy of the name.
        static bool is(const JitContext& ctx, std::string_view className);

        // The class in a function's qualified name ("A::f/int" -> "A"), "" for
        // a global function.
        static std::string ofFunction(const std::string& qualifiedName);

        // Whether `ancestor` is a proper ancestor of `className`.
        static bool isSubclassOf(const std::string& className, const std::string& ancestor, const JitContext& ctx);

        // Where the instruction at `ip` was written.
        static errors::SourceLocation locationOf(const JitContext& ctx, size_t ip);
    };
}
