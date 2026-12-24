#include "StructuralEqualityPolicy.hpp"
#include <cstddef>
#include <utility>

#include "../../../ast/GenericType.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../constants/SecurityConstants.hpp"
#include "../../../errors/InheritanceException.hpp"
#include "../../../value/ValueType.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../shared/ClassShapePolicy.hpp"

namespace optimizer::passes::structural_equality
{
    namespace
    {
        // Method lookup shared with the Lombok pass (single definition in
        // shared::findMethod) so both passes agree on member detection.
        using shared::findMethod;
    }

    bool StructuralEqualityPolicy::declaresHashCode(const ast::ClassNode* node)
    {
        return findMethod(node, "hashCode", 0, /*skipSynthetic*/ true) != nullptr;
    }

    bool StructuralEqualityPolicy::declaresEquals(const ast::ClassNode* node)
    {
        return findMethod(node, "equals", 1, /*skipSynthetic*/ true) != nullptr;
    }

    bool StructuralEqualityPolicy::hasAnyHashCode(const ast::ClassNode* node)
    {
        return findMethod(node, "hashCode", 0, /*skipSynthetic*/ false) != nullptr;
    }

    bool StructuralEqualityPolicy::hasAnyEquals(const ast::ClassNode* node)
    {
        return findMethod(node, "equals", 1, /*skipSynthetic*/ false) != nullptr;
    }

    bool StructuralEqualityPolicy::requestsEquality(const ast::ClassNode* node)
    {
        return node->hasAnnotation("Data") || node->hasAnnotation("EqualsAndHashCode");
    }

    bool StructuralEqualityPolicy::isShapeSkippable(const ast::ClassNode* node)
    {
        // MYT-728: a generic or abstract class gets equality only when it asks for it.
        return shared::isSkippableShape(node) ||
               ((node->isGeneric() || node->isAbstract()) && !requestsEquality(node));
    }

    std::vector<const ast::FieldNode*>
    StructuralEqualityPolicy::collectOwnInstanceFields(const ast::ClassNode* node)
    {
        return shared::collectOwnInstanceFields(node);
    }

    namespace
    {
        // Bounds the walks: a cyclic `extends` is reported after this pass.
        using constants::security::MAX_INHERITANCE_DEPTH;

        // Which of the two methods one class has itself, and whether each is synthetic.
        struct OwnPair
        {
            bool hashCode = false;
            bool equals = false;
            bool declared = false;  // at least one is user-written
        };

        OwnPair ownPair(const ast::ClassNode* node)
        {
            return {StructuralEqualityPolicy::hasAnyHashCode(node), StructuralEqualityPolicy::hasAnyEquals(node),
                    StructuralEqualityPolicy::declaresHashCode(node) || StructuralEqualityPolicy::declaresEquals(node)};
        }

        OwnPair ownPair(const runtimeTypes::klass::ClassDefinition& definition)
        {
            const auto hash = definition.findInstanceMethod("hashCode", 0);
            const auto eq = definition.findInstanceMethod("equals", 1);
            return {hash != nullptr, eq != nullptr, (hash && !hash->isSynthetic()) || (eq && !eq->isSynthetic())};
        }

        // One step of a walk up the ancestors: a class of the program (node) or
        // a loaded one (definition).
        struct Ancestor
        {
            const ast::ClassNode* node = nullptr;
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> definition;

            explicit operator bool() const { return node || definition; }
            std::string name() const { return node ? node->getClassName() : definition->getName(); }
            std::string parentName() const
            {
                return node ? node->getParentClassName() : definition->getParentClassName();
            }
            bool hasInstanceFields() const
            {
                return node ? !StructuralEqualityPolicy::collectOwnInstanceFields(node).empty()
                            : definition->getIndexedFieldCount() != 0;
            }
            OwnPair pair() const { return node ? ownPair(node) : ownPair(*definition); }
        };

        // Empty for Object, for no parent and for an unknown one (reported elsewhere).
        Ancestor findParent(const std::string& declaredName, const ClassLookup& classes)
        {
            // MYT-498: a generic parent ("Base<Tag>") is registered as Base.
            const std::string name = ::types::TypeConversionUtils::extractBaseTypeName(declaredName);
            if (name.empty() || name == "Object") return {};
            if (auto it = classes.program.find(name); it != classes.program.end()) return {it->second, nullptr};
            return {nullptr, classes.environment ? classes.environment->findClass(name) : nullptr};
        }

        // The nearest ancestor with a user-written hashCode or equals (empty
        // when none), and how many classes lie between it and node.
        std::pair<Ancestor, size_t> findEqualityDeclaringAncestor(const ast::ClassNode* node, const ClassLookup& classes)
        {
            Ancestor current = findParent(node->getParentClassName(), classes);
            for (size_t depth = 0; current && depth < MAX_INHERITANCE_DEPTH; ++depth)
            {
                if (current.pair().declared) return {current, depth};
                current = findParent(current.parentName(), classes);
            }
            return {};
        }
    }

    bool StructuralEqualityPolicy::ancestorsHaveNoInstanceFields(const ast::ClassNode* node, const ClassLookup& classes)
    {
        std::string parentName = node->getParentClassName();
        for (size_t depth = 0; depth < MAX_INHERITANCE_DEPTH; ++depth)
        {
            const Ancestor parent = findParent(parentName, classes);
            if (!parent)
            {
                // An unknown parent may have fields.
                const std::string base = ::types::TypeConversionUtils::extractBaseTypeName(parentName);
                return base.empty() || base == "Object";
            }
            if (parent.hasInstanceFields()) return false;
            parentName = parent.parentName();
        }
        return false;
    }

    bool StructuralEqualityPolicy::hasKnownParent(const ast::ClassNode* node, const ClassLookup& classes)
    {
        return static_cast<bool>(findParent(node->getParentClassName(), classes));
    }

    bool StructuralEqualityPolicy::inheritsSyntheticPair(const ast::ClassNode* node, const ClassLookup& classes)
    {
        Ancestor current = findParent(node->getParentClassName(), classes);
        for (size_t depth = 0; current && depth < MAX_INHERITANCE_DEPTH; ++depth)
        {
            const OwnPair pair = current.pair();
            if (pair.hashCode || pair.equals) return pair.hashCode && pair.equals && !pair.declared;
            current = findParent(current.parentName(), classes);
        }
        return false;
    }

    bool StructuralEqualityPolicy::parentHasHashCodeMethod(const ast::ClassNode* node, const ClassLookup& classes)
    {
        const Ancestor parent = findParent(node->getParentClassName(), classes);
        return parent && parent.pair().hashCode;
    }

    bool StructuralEqualityPolicy::parentHasEqualsMethod(const ast::ClassNode* node, const ClassLookup& classes)
    {
        const Ancestor parent = findParent(node->getParentClassName(), classes);
        return parent && parent.pair().equals;
    }

    bool StructuralEqualityPolicy::allFieldsSafeForSynthesis(
        const std::vector<const ast::FieldNode*>& ownFields,
        bool annotationRequested)
    {
        for (const auto* field : ownFields)
        {
            auto genericType = field->getGenericType();
            if (!genericType) return false;

            // Parameterized generics (Array<T>, Promise<T>, collection types)
            // have no guaranteed value-equality contract in either tier.
            if (genericType->isParameterized()) return false;

            if (!annotationRequested)
            {
                // Automatic MYT-274 synthesis: int-primitive fields only.
                // The codegen does direct integer arithmetic on those (no
                // method dispatch). Everything else falls back to the slow
                // Object native so we never silently change value-equality
                // semantics for a class the user never opted into.
                if (genericType->isNullable()) return false;
                if (genericType->isGenericParameter()) return false;
                if (genericType->getConcreteType() != ::value::ValueType::INT) return false;
                continue;
            }

            // Opt-in via @Data / @EqualsAndHashCode: the pre-staged codegen
            // handles class/interface references (string-variant types) by
            // dispatching `.equals()` / `.hashCode()` through Object, with null
            // guards — so accept them regardless of nullability.
            if (genericType->isGenericParameter()) continue;

            ::value::ValueType vt = genericType->getConcreteType();
            const bool supported =
                vt == ::value::ValueType::INT || vt == ::value::ValueType::FLOAT ||
                vt == ::value::ValueType::BOOL || vt == ::value::ValueType::STRING ||
                vt == ::value::ValueType::OBJECT;
            if (!supported) return false;

            // The codegen's null-guard path is OBJECT-only. A nullable
            // INT/FLOAT/BOOL would slip through the fast `!=` / arithmetic
            // path with no null handling, so keep those unsupported; `!=` and
            // the hash of a string take null.
            if (genericType->isNullable() &&
                vt != ::value::ValueType::OBJECT && vt != ::value::ValueType::STRING)
            {
                return false;
            }
        }
        return true;
    }

    bool StructuralEqualityPolicy::inheritsDeclaredEquality(const ast::ClassNode* node, const ClassLookup& classes)
    {
        if (declaresHashCode(node) || declaresEquals(node)) return false;
        if (requestsEquality(node)) return false;
        if (!collectOwnInstanceFields(node).empty()) return false;
        return static_cast<bool>(findEqualityDeclaringAncestor(node, classes).first);
    }

    void StructuralEqualityPolicy::enforceParentConflictRule(
        const ast::ClassNode* node,
        const ClassLookup& classes)
    {
        if (declaresHashCode(node) && declaresEquals(node)) return;  // child fully overrides — fine.

        const auto [parent, depth] = findEqualityDeclaringAncestor(node, classes);
        if (!parent) return;

        const std::string relation =
            depth == 0 ? "inherits from" : "transitively inherits from";
        throw errors::InheritanceException(
            "Class '" + node->getClassName() +
            "' " + relation + " '" + parent.name() +
            "' which declares its own hashCode/equals; '" +
            node->getClassName() +
            "' must override BOTH explicitly. Auto-synthesizing only "
            "one (or none) would silently disagree with the parent's "
            "equals/hashCode contract.",
            node->getClassName(),
            parent.name(),
            node->getLocation());
    }
}
