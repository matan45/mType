#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include "../runtime/utils/FieldBinding.hpp"

namespace runtimeTypes::klass { class ObjectInstance; }

namespace vm::jit
{
    struct JitContext;

    /**
     * The checks of a field access in compiled code, for the helpers of
     * GET_FIELD / SET_FIELD and of ARRAY_GET_FIELD / ARRAY_SET_FIELD. They run
     * when an inline cache misses: a cached entry was checked for its site,
     * and one site has one calling class. All of them throw the interpreter's
     * error; the helper that calls them stores it on the context.
     */
    class JitFieldAccess
    {
    public:
        // The field the instruction at `ip` means on the object.
        static runtime::utils::FieldBinding bind(const runtimeTypes::klass::ObjectInstance& instance,
                                                 const std::string& fieldName, JitContext* ctx, size_t ip);
        static runtime::utils::FieldBinding bind(const value::ValueObject& object,
                                                 const std::string& fieldName, JitContext* ctx, size_t ip);

        // Private, protected: whether the compiled code's class may access it.
        static void requireAccess(const runtime::utils::FieldBinding& field, const std::string& fieldName,
                                  JitContext* ctx, size_t ip);

        // MYT-632: the error of a second store into a final field.
        [[noreturn]] static void throwFinalStore(const std::string& fieldName, JitContext* ctx, size_t ip);

        // The interpreter's order: the final check, then the access check.
        static void requireStore(const runtime::utils::FieldBinding& field, const std::string& fieldName,
                                 bool reassignsFinal, JitContext* ctx, size_t ip);
    };
}
