#pragma once
#include <string>
#include "CompilerContext.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../value/ValueType.hpp"

namespace vm::compiler::visitors
{
    /**
     * A value that decides which way to go: the condition of if, while, do,
     * for and ?:, and an operand of !, && and ||. It is a bool, or a Bool (also
     * a `T extends Bool`), which is unboxed. An object, a promise or a string
     * used to compile too and counted as true; a Bool that may be null failed
     * when it ran.
     */
    class ConditionCompiler
    {
    public:
        // Compiles a condition and leaves a bool on the stack. `place` names
        // it in an error: "The condition of 'if'".
        static void compile(CompilerContext& ctx, ast::ASTNode* condition, const std::string& place);

        // Makes an operand of `symbol` ("&&"), which has just been compiled, a bool.
        static void operandToBool(CompilerContext& ctx, ast::ASTNode* operand, value::ValueType type,
                                  const std::string& className, const std::string& symbol);

    private:
        // Throws a TypeException for a value that is known to be neither a bool
        // nor a Bool. False when its type is not known here.
        static bool requireBool(CompilerContext& ctx, ast::ASTNode* condition, value::ValueType type,
                                const std::string& className, const std::string& place);
    };
}
