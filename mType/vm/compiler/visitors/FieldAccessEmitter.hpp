#pragma once
#include <string>
#include "CompilerContext.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/NodeClassesDeclaration.hpp"

namespace vm::compiler::visitors
{
    /**
     * Emits the instructions that read or write a field by name, with the
     * class that declares the field when the receiver's static type tells it.
     *
     * A subclass may redeclare a field, which gives the object two fields of
     * one name. As in Java, the static type of the receiver picks the one
     * meant: `this.n` in the parent's code is the parent's n, for a read and
     * for a write. vm::runtime::utils::FieldBinding resolves the operand.
     */
    class FieldAccessEmitter
    {
    public:
        explicit FieldAccessEmitter(CompilerContext& context);

        // The static type whose field `receiver.f` means: a variable's
        // declared type, else the expression's ("" when unknown).
        std::string receiverType(ast::ASTNode* receiver) const;

        // The class that declares `field` for a receiver of that type; "" when
        // it is not known (Object, a type parameter).
        std::string declaringClass(const std::string& receiverType, const std::string& field) const;

        // `opcode` (GET_FIELD, SET_FIELD, INLINE_GET_FIELD, ARRAY_GET_FIELD,
        // ARRAY_SET_FIELD) with its operands [field name, declaring class?].
        void emit(bytecode::OpCode opcode, const std::string& field, const std::string& receiverType,
                  ast::ASTNode* site) const;

    private:
        CompilerContext& ctx;
    };
}
