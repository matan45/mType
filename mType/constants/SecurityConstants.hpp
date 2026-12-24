#pragma once
#include <cstddef>

namespace constants
{
    /**
     * Security limits for hardening the interpreter against malicious input
     * (crafted .mt source files or .mtc bytecode).
     *
     * Centralized so all caps are tunable in one place. Values were chosen
     * generously to leave headroom for legitimate generated code while still
     * preventing the unbounded allocation / unbounded recursion classes of
     * vulnerability identified in the security audit (MYT-29).
     */
    namespace security
    {
        // === Bytecode deserialization caps ===
        constexpr size_t MAX_CONSTANT_POOL_ENTRIES   = 1'000'000;
        constexpr size_t MAX_INSTRUCTION_COUNT       = 1'000'000;
        // Raised from 16 to 64 (MYT-62): lambda DEFINE_LAMBDA instructions encode
        // captured variables, parameter types, and metadata as operands. A block
        // lambda with several captures and a typed functional interface can
        // legitimately reach 34+ operands. 64 still bounds allocation tightly.
        // MYT-612: the most an instruction holds (its operand count is a
        // uint8_t). It was 64, so a LAMBDA in a frame with about 15 locals
        // (5 + params + 2 per capture + 2 per local) could not be loaded.
        constexpr size_t MAX_OPERANDS_PER_INSTR      = 255;
        constexpr size_t MAX_FUNCTION_COUNT          = 100'000;
        constexpr size_t MAX_PARAMETERS_PER_FUNCTION = 256;
        constexpr size_t MAX_EXCEPTION_TABLE_ENTRIES = 100'000;
        constexpr size_t MAX_STRING_BYTES            = 1 << 24; // 16 MiB cap on individual serialized strings

        // === VM runtime caps ===
        constexpr size_t MAX_LOCAL_STACK_PER_FRAME   = 100'000;

        // === Parser / lexer caps ===
        // NOTE: each expression descent burns ~13 RecursionDepthGuard frames
        // (parseTernary + 10 parseBinaryLevel layers + parseUnary + parsePostfix),
        // so a parenthesized sub-expression `(...)` consumes ~13 units of
        // budget per nesting level. 1024 / 13 ≈ 78 paren levels — well above
        // anything legitimate code generators emit, while still catching
        // pathological depth before the C++ call stack runs out (typically
        // ~5000 frames on default thread stacks).
        constexpr size_t MAX_PARSER_RECURSION_DEPTH  = 1024;
        // How tall a syntax tree the parser builds. A long chain (`a + b + c`,
        // `x.f().g()`) is parsed in a loop, but it is a left-deep tree, and
        // the compiler, the language server and the nodes' destructors recurse
        // once per level. The levels are weighted by the native stack the
        // compiler needs for them (ParserContextState: 0.9 KB per unit at
        // most), so the tallest tree takes about 0.75 MB of the 1 MB that is
        // the Windows default. A Debug build needs up to 6 MB
        // (reserveNativeStack in premake5.lua).
        constexpr size_t MAX_SYNTAX_TREE_HEIGHT      = 800;
        // How many ancestors a class (Object included) or an interface (its
        // longest path of `extends`) can have. The compiler reports more
        // (InheritanceException::tooDeep) and every walk up the ancestors
        // stops here, so that none misses one of a program that compiled.
        constexpr size_t MAX_INHERITANCE_DEPTH       = 100;
        // Above every tree the parser accepts: a backstop for trees that
        // optimizer passes build.
        constexpr size_t MAX_OPTIMIZER_DEPTH         = 1024;
        // The `<...>` and `[]` in one type.
        constexpr int    MAX_TYPE_NESTING            = 255;
        constexpr size_t MAX_IDENTIFIER_LENGTH       = 1024;
        constexpr size_t MAX_NUMBER_LITERAL_LENGTH   = 256;
        constexpr size_t MAX_STRING_LITERAL_LENGTH   = 1 << 20;   // 1 MiB

        // === Array dimension caps ===
        constexpr size_t MAX_ARRAY_DIMENSION_PRODUCT = 100'000'000;

        // === .mtcLib library caps ===
        constexpr size_t MAX_MTCLIB_DEPENDENCIES   = 1'000;
        constexpr size_t MAX_MTCLIB_EXPORTS        = 100'000;
        constexpr size_t MAX_MTCLIB_IMPORTS        = 100'000;
        constexpr size_t MAX_MTCLIB_PAYLOAD_SIZE   = 256 * 1024 * 1024;  // 256 MiB
    }
}
