#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../../environment/registry/OverrideSignature.hpp"

namespace vm::compiler::registration
{
    /**
     * MYT-732: which inherited method a method overrides, and whether its
     * return type allows that. Parameters are compared after the parent's type
     * parameters are bound through every `extends` clause in between; see
     * OverrideSignature for what does not count as a difference.
     */
    class OverrideMatcher
    {
    public:
        using ClassDefPtr = std::shared_ptr<runtimeTypes::klass::ClassDefinition>;
        using MethodDefPtr = std::shared_ptr<runtimeTypes::klass::MethodDefinition>;
        using Bindings = runtimeTypes::klass::OverrideSignature::Bindings;

        // A method of an ancestor, with that ancestor's type parameters as the
        // checked class binds them.
        struct Inherited
        {
            MethodDefPtr method;
            ClassDefPtr owner;
            Bindings bindings;
        };

        OverrideMatcher(std::shared_ptr<environment::Environment> environment, ClassDefPtr childClass);

        // The nearest inherited method that `childMethod` overrides.
        std::optional<Inherited> findOverridden(const MethodDefPtr& childMethod) const;

        // The nearest inherited method with the name and parameter count of
        // `childMethod` that no method of the class overrides.
        std::optional<Inherited> findNotOverridden(const MethodDefPtr& childMethod) const;

        // The nearest inherited method with the name and parameters of
        // `childMethod` that is static where `childMethod` is not, or the
        // other way round. A private one is not inherited.
        std::optional<Inherited> findStaticConflict(const MethodDefPtr& childMethod) const;

        // Whether `childMethod` may return what it declares where `inherited`
        // is expected: the same type, or a subtype (also inside a Promise),
        // and nullable only if the inherited one is.
        bool returnTypeFits(const MethodDefPtr& childMethod, const Inherited& inherited) const;

        // Return types as an error message shows them, `?` included.
        static std::string returnTypeShown(const MethodDefPtr& method, const Bindings& bindings = {});

    private:
        using Methods = std::vector<MethodDefPtr>;

        std::shared_ptr<environment::Environment> environment;
        ClassDefPtr childClass;
        std::vector<std::pair<ClassDefPtr, Bindings>> ancestors;  // nearest first

        // The methods of that name that `owner` hands down.
        static Methods inheritedFrom(const ClassDefPtr& owner, const std::string& name);
        static bool overrides(const MethodDefPtr& childMethod, const Inherited& inherited);
        bool overriddenByAny(const Inherited& inherited) const;
        bool returnTypeAssignable(const std::string& expected, const std::string& actual) const;
    };
}
