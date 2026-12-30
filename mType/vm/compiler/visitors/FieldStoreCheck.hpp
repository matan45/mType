#pragma once
#include <memory>
#include <optional>
#include <string>
#include "CompilerContext.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"

namespace vm::compiler::visitors
{
    /**
     * MYT-600: assignability of writes to fields: `obj.f = v`, `this.f = v`,
     * `arr[i].f = v`, `super.f = v`, an unqualified `f = v` inside a method,
     * `C::F = v`, and field initializers. Field writes had no type check.
     *
     * The declared field type is seen through the receiver's static type, so
     * writing `b.v` on a `Bx<Num>` checks against `Num` rather than `T`, and an
     * inherited field of `Child extends Base<Num>` is substituted the same way
     * (SupertypeProjector). The rule itself is TypeValidator::validateAssignment.
     *
     * Conservative by design: an unknown value type, or a field / value type
     * that mentions a type parameter, is not checked.
     *
     * MYT-604: a literal `null` (as for locals, only the literal) needs a
     * field declared `?`, or a bare type-parameter field whose parameter may
     * be nullable (MYT-280: unbounded, or a nullable constraint). A receiver
     * that binds the parameter decides: `Box<Num>` takes no null, `Box<Num?>`
     * does (MYT-727, MYT-735). Fields whose declaration is not known (library
     * metadata) accept null.
     *
     * MYT-606: a `float` field always receives a float: an int value is
     * widened (NumericWidening) after the check. A field of a box class
     * always receives a box: `Int y = 4` used to hold the int.
     */
    class FieldStoreCheck
    {
    public:
        explicit FieldStoreCheck(CompilerContext& context);

        // `receiverType`: the receiver's static class name ("Bx<Num>", or the
        // current class for `this`, unqualified fields and initializers).
        // `value` has already been compiled and is on top of the stack:
        // validateStore, then emitConversion.
        void checkStore(const std::string& receiverType,
                        const std::string& fieldName,
                        ast::ASTNode* value,
                        const ast::SourceLocation& location) const;

        // MYT-632: a final instance field is assigned only by a constructor of
        // the class that declares it, through `this` (`this.f = v`; an
        // unqualified `f = v` is refused by StatementCompiler::emitFieldStore).
        // A lambda written in a constructor is not the constructor, and a
        // subclass constructor does not assign its parent's final fields.
        // `throughThis`: the receiver is `this`. A second store by the
        // constructor itself is refused at run time
        // (vm::runtime::utils::finalField).
        void checkFinal(const std::string& receiverType,
                        const std::string& fieldName,
                        bool throughThis,
                        const ast::SourceLocation& location) const;

        // `C::F = v` in top-level code: a private or protected field is
        // refused, as the read is. At run time the store cannot be told from
        // the class's own static initializer, which runs in global scope too.
        void checkStaticAccessFromGlobalScope(const std::string& className,
                                              const std::string& fieldName,
                                              const ast::SourceLocation& location) const;

        // MYT-632: `receiver` is the `this` expression.
        static bool isThisReceiver(const ast::ASTNode* receiver);

        // The assignability check alone; emits nothing.
        void validateStore(const std::string& receiverType,
                           const std::string& fieldName,
                           ast::ASTNode* value,
                           const ast::SourceLocation& location) const;

        // Converts the value on top of the stack to the field's type: a
        // primitive for a field of its box class is boxed, a box for a
        // primitive field unboxed (MYT-649), an int for a float one widened
        // (MYT-606).
        void emitConversion(const std::string& receiverType,
                            const std::string& fieldName,
                            ast::ASTNode* value) const;

        // MYT-606: the field's declared type seen through the receiver
        // ("float", "Animal[]", "Num" for `T` on a `Bx<Num>`), or "" when the
        // field is unknown. Usable before the value is compiled.
        std::string fieldTypeName(const std::string& receiverType,
                                  const std::string& fieldName) const;

        // MYT-606: the expected-type context to compile `value` under before
        // it is stored into the field: an array literal takes the field's
        // element type (`h.pets = [new Dog()]` on an Animal[] field), and the
        // field's type binds what a function call leaves open (MYT-752).
        types::ExpectedTypeContext valueContext(const std::string& receiverType,
                                                const std::string& fieldName,
                                                ast::ASTNode* value) const;

        // MYT-749: whether the field may hold null, as its class or the
        // receiver's type arguments declare it. False for an unknown field.
        bool takesNull(const std::string& receiverType, const std::string& fieldName) const;

    private:
        using ClassPtr = std::shared_ptr<runtimeTypes::klass::ClassDefinition>;

        struct FieldTarget
        {
            value::ValueType type;
            std::string typeName;     // declared type seen through the receiver
            ClassPtr owner;
            std::string declaredName; // MYT-604: as declared, unsubstituted
            runtimeTypes::klass::FieldNullability nullability;
            bool boundNullable;       // MYT-727: the receiver binds it to `X?`
            bool bound;               // no type parameter is left open by a raw receiver
        };

        CompilerContext& ctx;

        std::optional<FieldTarget> resolveField(const std::string& receiverType,
                                                const std::string& fieldName) const;
        bool acceptsNull(const FieldTarget& target) const;
        // validateStore for one value: a branch of a conditional expression.
        void validateValue(const FieldTarget& target, ast::ASTNode* value, const ast::SourceLocation& location) const;
        // The class half of it: `value`'s type against the field's.
        void validateStoredClass(const FieldTarget& target, ast::ASTNode* value,
                                 const ast::SourceLocation& location) const;
    };
}
