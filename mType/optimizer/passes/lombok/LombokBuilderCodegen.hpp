#pragma once

#include "../../../ast/NodeClassesDeclaration.hpp"
#include "../../../errors/SourceLocation.hpp"
#include "../shared/GeneratedCodePlace.hpp"
#include <memory>
#include <string>
#include <vector>

namespace optimizer::passes::lombok
{
    // Builds the companion `<Class>Builder` class and the static `builder()`
    // factory method for @Builder. The builder mirrors every instance field of
    // the target class with a fluent setter and a `build()` that constructs the
    // target via its all-args constructor (which the pass ensures exists).
    // A node carries `at`, the place that asked for the builder, or the place of
    // the field it is for.
    class LombokBuilderCodegen
    {
    public:
        static std::string builderClassName(const std::string& ownerName)
        {
            return ownerName + "Builder";
        }

        // The sibling `<Class>Builder` class (added as a top-level statement).
        // `allFields` are the inherited-then-own fields, matching the order of
        // the target's all-args constructor.
        static std::unique_ptr<ast::ClassNode> buildBuilderClass(
            const ast::ClassNode* owner,
            const std::vector<const ast::FieldNode*>& allFields,
            const shared::GeneratedCodePlace& place,
            const errors::SourceLocation& at);

        // `public static <Class>Builder builder() { return new <Class>Builder(); }`;
        // for a generic class `static <T1> builder(): <Class>Builder<T1>`.
        static std::unique_ptr<ast::MethodNode> buildBuilderFactory(
            const ast::ClassNode* owner,
            const errors::SourceLocation& at);
    };
}
