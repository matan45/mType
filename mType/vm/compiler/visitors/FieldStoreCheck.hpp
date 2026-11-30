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
     * Conservative by design:
     *  - an unknown value type, or a field / value type that mentions a type
     *    parameter, is not checked;
     *  - null is always accepted for object fields (field null safety is a
     *    separate change).
     */
    class FieldStoreCheck
    {
    public:
        explicit FieldStoreCheck(CompilerContext& context);

        // `receiverType`: the receiver's static class name ("Bx<Num>", or the
        // current class for `this`, unqualified fields and initializers).
        // `value` has already been compiled.
        void checkStore(const std::string& receiverType,
                        const std::string& fieldName,
                        ast::ASTNode* value,
                        const ast::SourceLocation& location) const;

    private:
        using ClassPtr = std::shared_ptr<runtimeTypes::klass::ClassDefinition>;

        struct FieldTarget
        {
            value::ValueType type;
            std::string typeName;
            ClassPtr owner;
        };

        CompilerContext& ctx;

        std::optional<FieldTarget> resolveField(const std::string& receiverType,
                                                const std::string& fieldName) const;
        std::string substituteOwnerParameters(const std::string& receiverType,
                                              const ClassPtr& owner,
                                              const std::string& declaredType) const;
        bool mentionsTypeParameter(const std::string& typeName, const ClassPtr& owner) const;
    };
}
