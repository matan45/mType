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
     *
     * MYT-631: a call of a method that changes `this` follows the same rule
     * (`p.bump()`; ValueFieldWriteBack_Call.cpp). The call runs on an
     * instance built from the value object (VALUE_TO_OBJECT), and the
     * instance is turned back and stored where the receiver came from. An
     * array element and a field of one are stored too (through compiler
     * temporaries); a call on a temporary changes a copy, as in C#.
     */
    class ValueFieldWriteBack
    {
    public:
        using Emit = std::function<void()>;

        explicit ValueFieldWriteBack(CompilerContext& context);

        // The value class the type `typeName` names, "" for any other type. A
        // type parameter names its bound (`T extends Point`): a value class
        // has no subclass, so T is that class.
        static std::string valueClassNamed(const CompilerContext& ctx, const std::string& typeName);

        // Whether a store to a field of `receiver` must write the receiver back.
        bool applies(ast::ASTNode* receiver) const;

        // The type that declares the fields of `object`: its static type, and
        // for a type parameter the class it is bound to ("" for none).
        std::string fieldOwnerType(ast::ASTNode* object) const;

        // Emits `receiver.field = <value>`. `emitFieldValue` leaves the
        // field's new value on the stack, and runs with the object whose
        // field changes on top of the stack. When `site` is the statement
        // being compiled (ctx.currentStatement), leaves what the last store
        // leaves (StatementCleanup discards it); in an expression it leaves
        // the field's new value, read back from the stored copy.
        void emit(ast::ASTNode* receiver, const std::string& field, const Emit& emitFieldValue,
                  ast::ASTNode* site);

        // The same for a value whose evaluation may change the receiver itself
        // (`v.x = (v.y = 3)`, `v.x += f()`): it is evaluated before the value
        // object is read, or the copy written back would not have the change.
        // An object the receiver is reached through (`next().v.x = f()`) still
        // comes first: `emitFieldValue` runs with that object on top of the
        // stack, or with nothing for a variable.
        void emitValueFirst(ast::ASTNode* receiver, const std::string& field, const Emit& emitFieldValue,
                            ast::ASTNode* site);

        // With that object on top of the stack: reads `receiver` through it.
        void emitReceiverOf(ast::ASTNode* receiver, ast::ASTNode* site);

        // MYT-631: whether `call` is a call to a method that changes `this`
        // (MethodDefinition::mutatesThis) on a value object that lives
        // somewhere a changed value can be stored: a variable, a field
        // (through any chain of fields), an array element. A call on a
        // temporary (a call result, `new`, a cast) runs on a copy, as in C#.
        // Throws when the changed value would have to go into a final
        // variable or field.
        bool appliesToCall(ast::MethodCallNode* call) const;

        // Emits `call` so that the receiver holds the changed value
        // afterwards. One value is left on the stack: the call's result, or
        // for a call statement (ctx.currentStatement) a value nobody reads.
        // `emitCallOnReceiver` compiles the arguments and the call with the
        // receiver (an instance holding the value object's fields) on top of
        // the stack, and leaves the call's result.
        void emitCall(ast::MethodCallNode* call, const Emit& emitCallOnReceiver);

    private:
        CompilerContext& ctx;
        // Set by emitValueFirst: evaluates and keeps the value.
        Emit beforeReceiverIsRead;

        // The fields that lead from the value a write leaves on the stack to
        // the field it changed (empty: the value is the field's new value).
        using FieldPath = std::vector<std::string>;

        bool isValueObject(ast::ASTNode* node) const;
        // The value class of what `node` denotes ("" when it is not a value
        // object). A bare static field of the class the code is in counts
        // (`total` for `Registry::total`): type inference does not name it.
        std::string valueClassOf(ast::ASTNode* node) const;
        // The static type of `node`. A field seen through a type parameter is
        // the field of its bound, which type inference does not name.
        std::string typeNameOf(ast::ASTNode* node) const;
        // `keep`: leave a value on the stack even where the last store
        // consumes it (an expression reads the result through the path).
        FieldPath emitWrite(ast::ASTNode* target, const std::string& field, const Emit& emitFieldValue,
                            ast::ASTNode* site, bool keep);
        FieldPath emitVariableWrite(ast::VariableNode* variable, const std::string& field,
                                    const Emit& emitFieldValue, ast::ASTNode* site, bool keep);
        void emitStoreBack(const std::string& name, ast::ASTNode* site, bool keep);
        bool isInstanceFieldOfCurrentClass(const std::string& name) const;
        std::string staticFieldOfCurrentClass(const std::string& name) const;
        // Its declared type, and the field itself (null when `name` is not a
        // static field of the current class).
        std::string staticFieldTypeOfCurrentClass(const std::string& name) const;
        const ast::FieldNode* staticFieldNodeOfCurrentClass(const std::string& name) const;
        size_t frameStart() const;
        // `receiverType` picks the field of a reference object whose class
        // redeclares it (FieldAccessEmitter); a value object needs none.
        void emitSetField(const std::string& field, ast::ASTNode* site, const std::string& receiverType = "");
        // The compiler proved the object non-null before it compiled the value;
        // one that is read after the value may have become null.
        void markNonNullReceiver() const;

        // MYT-631: `target` can take a changed value object (see appliesToCall).
        bool storable(ast::ASTNode* target) const;
        // What a changed `target` would have to be stored into that may not
        // change ("final variable 'c'", "final field 'f'"); empty when
        // nothing is in the way.
        std::string finalTargetOf(ast::ASTNode* target) const;
        // Field `field` of `owner` (null: of the class the code is in, or a
        // `Class::field` name) is final.
        bool isFinalField(ast::ASTNode* owner, const std::string& field) const;
        // emitReplace for `array[index]`: both are evaluated once.
        void emitReplaceElement(ast::IndexAccessNode* element, const Emit& emitChanged, ast::ASTNode* site);
        // Replaces the value object `target` denotes by what `emitChanged`
        // makes of it: `emitChanged` runs with the current value object on
        // top of the stack and leaves the changed one. `target` is evaluated
        // once. Returns whether a value is left on the stack afterwards.
        bool emitReplace(ast::ASTNode* target, const Emit& emitChanged, ast::ASTNode* site);
        void emitGetField(const std::string& field, ast::ASTNode* site, const std::string& receiverType = "");
    };
}
