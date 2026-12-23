#pragma once
#include <cstddef>
#include <string>
#include "../../environment/registry/ClassDefinition.hpp"

namespace vm::jit
{
    struct JitContext;

    /**
     * The access check of a method call in compiled code, with the
     * interpreter's rules and error. It runs when a call site resolves its
     * target: a cached target was checked for its site, and one site has one
     * calling class.
     */
    class JitMethodAccess
    {
    public:
        // `found`: what `callName` means on the receiver's class. Nothing is
        // checked when that is no declared method.
        static void requireInstance(const runtimeTypes::klass::ClassDefinition::MethodLookupResult& found,
                                    const std::string& callName, size_t argCount, JitContext* ctx, size_t ip);

        // The static method "Class::name/int$static"; other names pass.
        static void requireStatic(const std::string& qualifiedName, size_t argCount, JitContext* ctx, size_t ip);
    };
}
