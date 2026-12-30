#include "StructuralEqualitySynthesisPass.hpp"
#include <chrono>
#include <unordered_set>
#include <vector>

#include "shared/GeneratedCodePlace.hpp"
#include "structural_equality/ObjectEqualityDelegate.hpp"
#include "structural_equality/StructuralEqualityCodegen.hpp"
#include "structural_equality/StructuralEqualityPolicy.hpp"

#include "../OptimizationResult.hpp"
#include "../base/OptimizationContext.hpp"
#include "../../ast/nodes/classes/ClassNode.hpp"
#include "../../ast/nodes/classes/MethodNode.hpp"
#include "../../ast/nodes/statements/ProgramNode.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../ast/utils/ImportClosure.hpp"

namespace optimizer::passes
{
    using namespace ast;
    using structural_equality::ClassLookup;
    using structural_equality::ClassRegistry;
    using structural_equality::ObjectEqualityDelegate;
    using structural_equality::StructuralEqualityCodegen;
    using structural_equality::StructuralEqualityPolicy;

    namespace
    {
        // Build a "ClassName -> ClassNode*" map for parent walks. MYT-652: it
        // holds the classes of every imported module too, so a class extending
        // an imported class composes with (or, when the parent has no
        // equals/hashCode, defers to) that parent, as in one file.
        ClassRegistry buildClassRegistry(const std::vector<ast::nodes::statements::ProgramNode*>& programs)
        {
            ClassRegistry registry;
            for (const auto* program : programs)
            {
                for (const auto& stmt : program->getStatements())
                {
                    if (auto* classNode = dynamic_cast<ClassNode*>(stmt.get()))
                    {
                        registry.emplace(classNode->getClassName(), classNode);
                    }
                }
            }
            return registry;
        }

        // Whether the class gets bodies that compare its own fields one by one,
        // composed with its parent's pair.
        bool isSynthesizable(const ClassNode* classNode, const std::vector<const FieldNode*>& ownFields,
                             bool composeHashWithSuper, bool composeEqWithSuper, const ClassLookup& classes)
        {
            if (StructuralEqualityPolicy::isShapeSkippable(classNode)) return false;

            // Correctness gate: if the parent has no hashCode/equals of its own
            // (skipped from synthesis because of unsafe fields), the child MUST
            // also skip — otherwise the synthesized child methods would silently
            // ignore parent fields, and two child instances with same own-fields
            // but different parent-fields would wrongly compare equal. Better
            // to fall back to the slow-but-correct Object native on both.
            // A class that asks for equality gets it when its ancestors (an
            // abstract base with methods only) have no field to miss.
            const bool eqRequested = StructuralEqualityPolicy::requestsEquality(classNode);
            if (StructuralEqualityPolicy::hasKnownParent(classNode, classes) &&
                (!composeHashWithSuper || !composeEqWithSuper) &&
                !(eqRequested && StructuralEqualityPolicy::ancestorsHaveNoInstanceFields(classNode, classes)))
            {
                return false;
            }

            // Nothing to hash AND no super to compose with -> skip.
            if (ownFields.empty() && !composeHashWithSuper && !composeEqWithSuper) return false;

            // Safety gate: only synthesize when every own field has a type the
            // codegen can handle. Classes that explicitly opt in via @Data /
            // @EqualsAndHashCode get the broadened field set (object/string/
            // float/bool); unannotated classes keep the conservative int-only
            // automatic synthesis so their value-equality semantics are
            // unchanged. Parameterized-generic fields fall back to the slow
            // Object native in both tiers.
            return StructuralEqualityPolicy::allFieldsSafeForSynthesis(ownFields, eqRequested);
        }

        // MYT-726: a class that gets no methods of its own would inherit an
        // ancestor's synthetic pair, which ignores its fields: B(1, "a") equalled
        // B(1, "b"). It gets Object's defaults instead.
        bool replaceInheritedPair(ClassNode* classNode, const ClassLookup& classes, const errors::SourceLocation& at)
        {
            if (!StructuralEqualityPolicy::inheritsSyntheticPair(classNode, classes)) return false;
            classNode->addMethod(ObjectEqualityDelegate::buildHashCodeMethod(at));
            classNode->addMethod(ObjectEqualityDelegate::buildEqualsMethod(at));
            return true;
        }

        // Which of hashCode and equals the class may get, as a (hash, eq) pair.
        // The pass runs until nothing changes: `hasAny*` counts the methods it
        // added in an earlier round.
        std::pair<bool, bool> missingMethods(const ClassNode* classNode, const ClassLookup& classes)
        {
            const bool needsHash = !StructuralEqualityPolicy::hasAnyHashCode(classNode);
            const bool needsEq = !StructuralEqualityPolicy::hasAnyEquals(classNode);
            if (classNode->isValueClass() || (!needsHash && !needsEq) ||
                StructuralEqualityPolicy::inheritsDeclaredEquality(classNode, classes))
            {
                return {false, false};
            }
            return {needsHash, needsEq};
        }

        // Mutates the class node in place by appending synthesized methods.
        // Returns counts via the (hash, eq) pair.
        std::pair<bool, bool> synthesizeForClass(ClassNode* classNode, const ClassLookup& classes,
                                                 const shared::GeneratedCodePlace& place)
        {
            const auto [needsHash, needsEq] = missingMethods(classNode, classes);
            if (!needsHash && !needsEq) return {false, false};

            // Parent-conflict detection considers ONLY user-declared parent
            // methods (synthetic-skipping); a parent that this same pass
            // synthesized doesn't count as a hand-written contract.
            // May throw InheritanceException — propagate so the user sees a
            // clear compile error instead of silently broken contracts.
            if (!StructuralEqualityPolicy::isShapeSkippable(classNode))
            {
                StructuralEqualityPolicy::enforceParentConflictRule(classNode, classes);
            }

            const auto ownFields = StructuralEqualityPolicy::collectOwnInstanceFields(classNode);

            // Per-method super-compose gate: only emit `super.hashCode()` /
            // `super.equals()` if the IMMEDIATE parent class has that method
            // itself (declared or synthesized); an inherited one would not
            // cover the parent's own fields.
            const bool composeHash = StructuralEqualityPolicy::parentHasHashCodeMethod(classNode, classes);
            const bool composeEq = StructuralEqualityPolicy::parentHasEqualsMethod(classNode, classes);

            const auto at = place.of(*classNode, {"EqualsAndHashCode", "Data"});

            if (!isSynthesizable(classNode, ownFields, composeHash, composeEq, classes))
            {
                const bool delegated = needsHash && needsEq && !ownFields.empty() &&
                                       replaceInheritedPair(classNode, classes, at);
                return {delegated, delegated};
            }

            if (needsHash)
            {
                classNode->addMethod(StructuralEqualityCodegen::buildHashCodeMethod(classNode, ownFields, composeHash, at));
            }
            if (needsEq)
            {
                classNode->addMethod(StructuralEqualityCodegen::buildEqualsMethod(classNode, ownFields, composeEq, at));
            }
            return {needsHash, needsEq};
        }

        // `classNode` after the ancestors the program declares: what a class gets
        // depends on what its parent got, not on their order in the file.
        void collectParentsFirst(ClassNode* classNode, const ClassRegistry& program,
                                 std::unordered_set<const ClassNode*>& seen, std::vector<ClassNode*>& ordered)
        {
            if (!seen.insert(classNode).second) return;
            const auto parent = program.find(
                ::types::TypeConversionUtils::extractBaseTypeName(classNode->getParentClassName()));
            if (parent != program.end()) collectParentsFirst(parent->second, program, seen, ordered);
            ordered.push_back(classNode);
        }

        std::vector<ClassNode*> classesParentsFirst(const std::vector<ProgramNode*>& programs,
                                                    const ClassRegistry& registry)
        {
            std::vector<ClassNode*> ordered;
            std::unordered_set<const ClassNode*> seen;
            for (const auto* module : programs)
            {
                for (const auto& stmt : module->getStatements())
                {
                    if (auto* classNode = dynamic_cast<ClassNode*>(stmt.get()))
                    {
                        collectParentsFirst(classNode, registry, seen, ordered);
                    }
                }
            }
            return ordered;
        }
    }

    StructuralEqualitySynthesisPass::StructuralEqualitySynthesisPass()
        : OptimizationPass("StructuralEqualitySynthesis", base::PassType::TRANSFORMATION)
    {
        dependencies = {};
    }

    std::unique_ptr<ASTNode> StructuralEqualitySynthesisPass::optimize(
        std::unique_ptr<ASTNode> node,
        base::OptimizationContext& context)
    {
        classesSynthesized = 0;
        hashCodeSynthesized = 0;
        equalsSynthesized = 0;
        transformationCount = 0;

        auto startTime = std::chrono::high_resolution_clock::now();

        auto* program = dynamic_cast<ProgramNode*>(node.get());
        if (!program)
        {
            // Synthesis only operates at program scope. If the optimizer is
            // ever invoked on a sub-tree, leave it untouched.
            executionTime = std::chrono::milliseconds(0);
            return node;
        }

        // MYT-652: the classes of imported modules too.
        const auto programs = ast::utils::collectProgramClosure(program);
        const ClassLookup classes{buildClassRegistry(programs), context.getEnvironment()};

        const shared::GeneratedCodePlace place(context.getConfig().isGeneratedCodePositioned());
        for (auto* classNode : classesParentsFirst(programs, classes.program))
        {
            auto [synthHash, synthEq] = synthesizeForClass(classNode, classes, place);
            if (synthHash) ++hashCodeSynthesized;
            if (synthEq) ++equalsSynthesized;
            if (synthHash || synthEq) ++classesSynthesized;
        }

        auto endTime = std::chrono::high_resolution_clock::now();
        executionTime = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
        transformationCount = hashCodeSynthesized + equalsSynthesized;

        if (transformationCount > 0)
        {
            context.setModified(true);
        }

        return node;
    }

    std::string StructuralEqualitySynthesisPass::getDescription() const
    {
        return "Structural Equality Synthesis (MYT-274): auto-generates fast "
               "hashCode/equals bytecode bodies for user classes that don't "
               "declare them, replacing the slow string-based Object default.";
    }

    void StructuralEqualitySynthesisPass::reportMetrics(OptimizationResult& result) const
    {
        PassMetrics metrics(
            getName(),
            transformationCount,
            executionTime,
            transformationCount > 0);
        result.addPassMetrics(metrics);
    }

    void StructuralEqualitySynthesisPass::reset()
    {
        classesSynthesized = 0;
        hashCodeSynthesized = 0;
        equalsSynthesized = 0;
        transformationCount = 0;
        executionTime = std::chrono::milliseconds(0);
    }
}
