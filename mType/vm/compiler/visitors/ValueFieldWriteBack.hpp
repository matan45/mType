#pragma once
#include <cstddef>
#include <functional>
#include <memory>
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
     * Where the value object comes from, its place
     * (ValueFieldWriteBack_Place.cpp):
     *  - a local, a global or a static field: stored back into it;
     *  - a field of an object (`o.p`), of `this` or of the parent
     *    (`super.p`): stored into that field;
     *  - an array element: stored into the array (`a[i].x = v` alone is one
     *    instruction, ARRAY_SET_FIELD, and does not come here);
     *  - a field of another value object (`a.b`, `a[i].b`): that object is
     *    replaced in its own place.
     * A temporary (a call result, `new`, a cast) has none: a store is a
     * compile error, as in C# (CS1612).
     * `this` in a value-class method is a materialised instance: unchanged.
     *
     * MYT-631: a call of a method that changes `this` follows the same rule
     * (`p.bump()`; ValueFieldWriteBack_Call.cpp). The call runs on an
     * instance built from the value object (VALUE_TO_OBJECT), and the
     * instance is turned back and stored where the receiver came from. A
     * call on a temporary changes a copy, as in C#.
     *
     * MYT-747: the value object is read after what may change it, the stored
     * value or the arguments of the call. What its place is reached through
     * (the object of `o.p`, array and index) is evaluated first, and once.
     */
    class ValueFieldWriteBack
    {
    public:
        using Emit = std::function<void()>;

        explicit ValueFieldWriteBack(CompilerContext& context);
        ~ValueFieldWriteBack();

        // The value class the type `typeName` names, "" for any other type. A
        // type parameter names its bound (`T extends Point`): a value class
        // has no subclass, so T is that class.
        static std::string valueClassNamed(const CompilerContext& ctx, const std::string& typeName);

        // Whether a store to a field of `receiver` must write the receiver back.
        bool applies(ast::ASTNode* receiver) const;

        // EffectScan, for the code being compiled: whether evaluating
        // `expression` may change a variable, a field or an element.
        bool mayChangeState(ast::ASTNode* expression) const;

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
        // `emitFieldValue` runs after emitBase().
        void emitValueFirst(ast::ASTNode* receiver, const std::string& field, const Emit& emitFieldValue,
                            ast::ASTNode* site);

        // Reads `receiver` while emitValueFirst evaluates the value, without
        // the objects that hold it.
        void emitCurrentValue(ast::ASTNode* receiver, ast::ASTNode* site);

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
        // `compileCall` compiles the call with ctx.callReceiver set, and
        // leaves the call's result.
        void emitCall(ast::MethodCallNode* call, const Emit& compileCall);

        // MYT-747: whether an argument of `call`, a call that changes nothing
        // itself, may change the value object it runs on: the method sees the
        // changed one, as through C#'s reference to the variable.
        bool readsReceiverLate(ast::MethodCallNode* call) const;
        // Emits such a call: `compileCall` as for emitCall.
        void emitCallOnLateReceiver(ast::MethodCallNode* call, const Emit& compileCall);

    private:
        CompilerContext& ctx;
        // Set by emitValueFirst: evaluates and keeps the value.
        Emit beforeReceiverIsRead;
        // The receiver is read after code that may have set it to null.
        bool readsLate = false;
        // Array and index of the element the place starts at, and what is
        // stored there: from emitBase() to emitStore().
        struct ElementSlots;
        std::unique_ptr<ElementSlots> elementSlots;

        bool isValueObject(ast::ASTNode* node) const;
        // The value class of what `node` denotes ("" when it is not a value
        // object). A bare static field of the class the code is in counts
        // (`total` for `Registry::total`): type inference does not name it.
        std::string valueClassOf(ast::ASTNode* node) const;
        // The static type of `node`. A field seen through a type parameter is
        // the field of its bound, which type inference does not name.
        std::string typeNameOf(ast::ASTNode* node) const;

        // The place `target` (storable()), in three steps. Evaluates, once,
        // what it is reached through: the object that has the field (`this`
        // for a bare field name) stays on the stack, array and index in
        // temporaries. A variable and `super.f` need nothing.
        void emitBase(ast::ASTNode* target, ast::ASTNode* site);
        // Pushes the value object, above the value objects that hold it.
        void emitRead(ast::ASTNode* target, ast::ASTNode* site);
        // Takes the changed value object and stores it, and what holds it.
        // Returns whether a value stays on the stack, always with `keep`: the
        // new value of the outermost value object of `target`.
        bool emitStore(ast::ASTNode* target, ast::ASTNode* site, bool keep);
        bool emitVariableStore(const std::string& name, ast::ASTNode* site, bool keep);
        void emitSuperStore(const std::string& field, ast::ASTNode* site, bool keep);
        // Ends the use of a place nothing is stored in.
        void releaseBase();
        // How many values emitRead() pushes.
        size_t readDepth(ast::ASTNode* target) const;
        // Whether emitBase() leaves an object on the stack.
        bool hasBaseObject(ast::ASTNode* target) const;
        // The fields that lead from the value emitStore() keeps to `target`.
        std::vector<std::string> pathInValue(ast::ASTNode* target) const;
        bool isBareField(ast::ASTNode* target) const;
        // Whether evaluating the arguments may change the receiver.
        bool argumentsMayChange(ast::MethodCallNode* call) const;
        // Whether a lambda or function anywhere in the enclosing body uses the
        // name: one that stands later in a loop may have run already.
        bool isUsedByNestedCallable(const std::string& name) const;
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
        void emitGetField(const std::string& field, ast::ASTNode* site, const std::string& receiverType = "");
    };
}
