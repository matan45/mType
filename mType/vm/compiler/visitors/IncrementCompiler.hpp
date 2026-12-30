#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include "CompilerContext.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/NodeClassesDeclaration.hpp"

namespace vm::compiler::visitors
{
    /**
     * `++` and `--`, prefix and postfix, on a local, a global, a static field,
     * a bare field name, a field (`obj.f`, `super.f`, a value object's field)
     * and an array element.
     *
     * MYT-633: postfix yields the value before the change and prefix the
     * value after it (as in Java, C# and C). Postfix used to yield the new
     * value, because a store leaves what it stored.
     *
     * Where nothing reads the value (a statement, ctx.currentStatement, which
     * a for loop's update is compiled as) the bytecode is what it was before:
     * load, INC or DEC, store (StatementCleanup adds the POP). Every loop
     * header and statement `i++` compiles to the same instructions as before
     * this change (checked on all the benchmarks' .mtc files), so the
     * peephole passes, OSR and the JIT see no difference. Where the value is
     * read:
     *  - prefix: load, step, store: the store leaves the new value (a static
     *    or array store consumes it, so a copy is kept first);
     *  - postfix: load, DUP, step, store, POP: the old value is left; a field
     *    or an element keeps the old value in a compiler temporary instead.
     *
     * Also fixed here: `a[i]++` stored nothing (it left a[i] + 1 on the
     * stack), and `C::s++` read as a value left none. Any other operand
     * (`f()++`, `(a + b)++`) is a compile error.
     */
    class IncrementCompiler
    {
    public:
        explicit IncrementCompiler(CompilerContext& context);

        static bool isIncrementOrDecrement(const ast::UnaryOpNode* node);

        void compile(ast::UnaryOpNode* node);

    private:
        CompilerContext& ctx;
        ast::UnaryOpNode* node = nullptr;
        bool valueRead = false;  // the expression's value is used
        bool postfix = false;
        std::string boxClass;  // the operand is an Int or a Float

        void compileName(ast::VariableNode* variable);
        // GET_STATIC / SET_STATIC: the store consumes the value.
        void compileStatic(const std::string& qualifiedName);
        // LOAD_LOCAL / STORE_LOCAL or LOAD_VAR / STORE_VAR: the store leaves the value.
        void compileStoreLeavesValue(bytecode::OpCode load, bytecode::OpCode store, uint64_t operand,
                                     uint64_t nameIndex, bool storeHasName);
        // A bare name of a field this class declares or inherits (`n++`).
        bool compileOwnField(const std::string& name);
        void compileField(ast::ASTNode* receiver, const std::string& fieldName);
        void requireWritableField(ast::ASTNode* receiver, const std::string& fieldName) const;
        void compileSuperField(ast::SuperMemberAccessNode* member);
        // `emitGet` reads and `emitSet` stores the element, or a field of it
        // (`a[i].f++`), with [array, index] on the stack.
        void compileElement(ast::IndexAccessNode* element, const std::function<void()>& emitGet,
                            const std::function<void()>& emitSet);

        void emit(bytecode::OpCode opcode);
        // Unboxes the value on top of the stack for the step when it is a box.
        void emitStep();
        // Steps the value on top of the stack and leaves, below it, a copy of
        // the value that is read: the store consumes the one on top.
        void emitStepForConsumingStore();
        size_t frameStart() const;
    };
}
