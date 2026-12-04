#pragma once
#include <functional>
#include <string>
#include <vector>
#include "../../../ast/NodeClassesDeclaration.hpp"

namespace ast
{
    class ASTNode;
}

namespace vm::compiler::visitors
{
    struct CompilerContext;

    /**
     * MYT-612: `p.x = v` where p's static class is a value class changes p
     * (C#'s rule for a struct variable): SET_FIELD builds a changed copy of
     * the value object, and the copy is stored back where p came from. The
     * copy used to be dropped, so the store did nothing in either tier.
     *
     * Where the value object comes from:
     *  - a local, a global or a static field: stored back into it;
     *  - a field of an object (`o.p.x = v`) or of `this`: stored into that
     *    field; a field of another value object (`a.b.x = v`) recurses up to
     *    the variable at the root;
     *  - an array element (`a[i].x = v`): ARRAY_SET_FIELD already does it
     *    (handled by the caller); a field of an element (`a[i].p.x = v`) and
     *    a temporary (a call result, `new`, a cast) are compile errors, as in
     *    C# (CS1612): there is nowhere to store the copy.
     * `this` in a value-class method is a materialised instance: unchanged.
     */
    class ValueFieldWriteBack
    {
    public:
        using Emit = std::function<void()>;

        explicit ValueFieldWriteBack(CompilerContext& context);

        // Whether a store to a field of `receiver` must write the receiver back.
        bool applies(ast::ASTNode* receiver) const;

        // Emits `receiver.field = <value>`. `emitFieldValue` leaves the
        // field's new value on the stack, and runs with the object whose
        // field changes on top of the stack. When `site` is the statement
        // being compiled (ctx.currentStatement), leaves what the last store
        // leaves (StatementCleanup discards it); in an expression it leaves
        // the field's new value, read back from the stored copy.
        void emit(ast::ASTNode* receiver, const std::string& field, const Emit& emitFieldValue,
                  ast::ASTNode* site);

    private:
        CompilerContext& ctx;

        // The fields that lead from the value a write leaves on the stack to
        // the field it changed (empty: the value is the field's new value).
        using FieldPath = std::vector<std::string>;

        bool isValueObject(ast::ASTNode* node) const;
        // `keep`: leave a value on the stack even where the last store
        // consumes it (an expression reads the result through the path).
        FieldPath emitWrite(ast::ASTNode* target, const std::string& field, const Emit& emitFieldValue,
                            ast::ASTNode* site, bool keep);
        FieldPath emitVariableWrite(ast::VariableNode* variable, const std::string& field,
                                    const Emit& emitFieldValue, ast::ASTNode* site, bool keep);
        void emitStoreBack(const std::string& name, ast::ASTNode* site, bool keep);
        bool isInstanceFieldOfCurrentClass(const std::string& name) const;
        std::string staticFieldOfCurrentClass(const std::string& name) const;
        size_t frameStart() const;
        void emitSetField(const std::string& field, ast::ASTNode* site);
        void emitGetField(const std::string& field, ast::ASTNode* site);
    };
}
