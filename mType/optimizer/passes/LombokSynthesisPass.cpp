#include "LombokSynthesisPass.hpp"
#include <chrono>

#include "lombok/LombokCodegen.hpp"
#include "lombok/LombokBuilderCodegen.hpp"
#include "lombok/LombokAstBuilders.hpp"

#include "../OptimizationResult.hpp"
#include "../base/OptimizationContext.hpp"
#include "../../ast/nodes/classes/ClassNode.hpp"
#include "../../ast/nodes/classes/FieldNode.hpp"
#include "../../ast/nodes/classes/MethodNode.hpp"
#include "../../ast/nodes/classes/ConstructorNode.hpp"
#include "../../ast/nodes/statements/ProgramNode.hpp"
#include "../../ast/utils/ImportClosure.hpp"
#include "../../types/TypeConversionUtils.hpp"

namespace optimizer::passes
{
    using namespace ast;
    using ast::nodes::statements::ProgramNode;
    using lombok::ClassRegistry;
    using lombok::LombokBuilderCodegen;
    using lombok::LombokCodegen;
    using lombok::LombokPolicy;

    namespace
    {
        // MYT-652: every class of the program and of the modules it imports, so
        // a class extending an imported class sees its parent's fields.
        ClassRegistry buildClassRegistry(const std::vector<ProgramNode*>& programs)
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

        // The classes of `program`, each after its parent when that is one of
        // them: the parent's generated constructors decide what the class gets.
        std::vector<ClassNode*> parentsFirst(const ProgramNode& program)
        {
            std::vector<ClassNode*> declared;
            std::unordered_map<std::string, ClassNode*> byName;
            for (const auto& stmt : program.getStatements())
            {
                auto* classNode = dynamic_cast<ClassNode*>(stmt.get());
                if (!classNode) continue;
                declared.push_back(classNode);
                byName.emplace(classNode->getClassName(), classNode);
            }

            std::vector<ClassNode*> ordered;
            std::unordered_set<const ClassNode*> placed;
            for (auto* classNode : declared)
            {
                std::vector<ClassNode*> chain;
                while (classNode && placed.insert(classNode).second)
                {
                    chain.push_back(classNode);
                    const auto parent = byName.find(
                        ::types::TypeConversionUtils::extractBaseTypeName(classNode->getParentClassName()));
                    classNode = parent == byName.end() ? nullptr : parent->second;
                }
                ordered.insert(ordered.end(), chain.rbegin(), chain.rend());
            }
            return ordered;
        }

        std::vector<const FieldNode*> concatFields(
            const std::vector<const FieldNode*>& a,
            const std::vector<const FieldNode*>& b)
        {
            std::vector<const FieldNode*> out;
            out.reserve(a.size() + b.size());
            for (const auto* f : a) out.push_back(f);
            for (const auto* f : b) out.push_back(f);
            return out;
        }
    }

    LombokSynthesisPass::LombokSynthesisPass()
        : OptimizationPass("LombokSynthesis", base::PassType::TRANSFORMATION)
    {
        dependencies = {};
    }

    void LombokSynthesisPass::processClass(
        ClassNode* classNode,
        const ClassRegistry& registry,
        const environment::Environment& environment,
        const shared::GeneratedCodePlace& place,
        std::vector<std::unique_ptr<ASTNode>>& newClasses,
        std::unordered_set<std::string>& queuedBuilders)
    {
        if (LombokPolicy::isShapeSkippable(classNode)) return;

        const bool data = classNode->hasAnnotation("Data");
        const bool wantGetter = data || classNode->hasAnnotation("Getter");
        const bool wantSetter = data || classNode->hasAnnotation("Setter");
        const bool wantToString = data || classNode->hasAnnotation("ToString");
        const bool wantNoArgs = classNode->hasAnnotation("NoArgsConstructor");
        const bool wantAllArgs = classNode->hasAnnotation("AllArgsConstructor");
        // A builder creates its class: AnnotationValidator rejects @Builder on
        // an abstract one.
        const bool wantBuilder = classNode->hasAnnotation("Builder") && !classNode->isAbstract();

        const auto own = LombokPolicy::collectOwnInstanceFields(classNode);
        // MYT-498: inherited fields of a generic parent come back seen through
        // the extends clause; their copies live here until synthesis ends.
        std::vector<std::unique_ptr<ast::FieldNode>> substitutedFields;
        const auto inherited = LombokPolicy::collectInheritedInstanceFields(classNode, registry, substitutedFields);
        const auto allFields = concatFields(inherited, own);

        // Field-level @Getter/@Setter: the @Target permits FIELD, so a single
        // field can opt in independently of any class-level annotation
        // (e.g. `@Getter private int x;` on an otherwise-unannotated class).
        bool anyFieldGetter = false;
        bool anyFieldSetter = false;
        for (const auto* f : own)
        {
            if (lombok::detail::fieldHasAnnotation(f, "Getter")) anyFieldGetter = true;
            if (lombok::detail::fieldHasAnnotation(f, "Setter")) anyFieldSetter = true;
        }

        if (!(data || wantGetter || wantSetter || wantToString ||
              wantNoArgs || wantAllArgs || wantBuilder ||
              anyFieldGetter || anyFieldSetter))
        {
            return;
        }

        // --- @Getter (class-level, or per-field @Getter) ---
        if (wantGetter || anyFieldGetter)
        {
            for (const auto* f : own)
            {
                if (!(wantGetter || lombok::detail::fieldHasAnnotation(f, "Getter")))
                    continue;
                if (LombokPolicy::hasMethod(classNode, lombok::detail::getterName(f->getName()), 0))
                    continue;
                classNode->addMethod(LombokCodegen::buildGetter(f, place.of(*f, "Getter")));
                ++methodsSynthesized;
            }
        }

        // --- @Setter (skips final fields; class-level or per-field) ---
        if (wantSetter || anyFieldSetter)
        {
            for (const auto* f : own)
            {
                if (!(wantSetter || lombok::detail::fieldHasAnnotation(f, "Setter")))
                    continue;
                if (f->getIsFinal()) continue;
                if (LombokPolicy::hasMethod(classNode, lombok::detail::setterName(f->getName()), 1))
                    continue;
                classNode->addMethod(LombokCodegen::buildSetter(f, place.of(*f, "Setter")));
                ++methodsSynthesized;
            }
        }

        // --- @ToString ---
        if (wantToString && !LombokPolicy::hasMethod(classNode, "toString", 0))
        {
            // Fold inherited + own fields, but drop inherited PRIVATE fields:
            // a subclass body cannot read them via `this.<field>` (runtime
            // access violation). Own fields are always readable from the
            // declaring class regardless of access.
            std::vector<const FieldNode*> toStringFields;
            toStringFields.reserve(allFields.size());
            for (const auto* f : inherited)
                if (lombok::detail::isInheritedFieldAccessible(f))
                    toStringFields.push_back(f);
            for (const auto* f : own)
                toStringFields.push_back(f);

            classNode->addMethod(LombokCodegen::buildToString(
                classNode, toStringFields, place.of(*classNode, {"ToString", "Data"})));
            ++methodsSynthesized;
        }

        // --- @Data required-args constructor (own final fields) ---
        if (data)
        {
            std::vector<const FieldNode*> required;
            for (const auto* f : own)
                if (f->getIsFinal()) required.push_back(f);

            // It calls no parent constructor, so a class with another one does
            // without it where the parent needs arguments.
            const bool hasOther = classNode->getConstructorCount() > 0 || wantNoArgs || wantAllArgs || wantBuilder;
            const bool shouldGenerate =
                (!required.empty() || classNode->getConstructorCount() == 0) &&
                !(hasOther && LombokPolicy::parentNeedsArguments(classNode, registry, environment));
            if (shouldGenerate)
            {
                auto ptypes = LombokPolicy::toParameterTypes(required);
                if (!LombokPolicy::hasConstructorWithSignature(classNode, ptypes))
                {
                    classNode->addConstructor(LombokCodegen::buildArgsConstructor(
                        required, place.of(*classNode, {"Data"})));
                    ++constructorsSynthesized;
                }
            }
        }

        // --- @NoArgsConstructor ---
        if (wantNoArgs && !LombokPolicy::hasNoArgConstructor(classNode))
        {
            classNode->addConstructor(LombokCodegen::buildNoArgsConstructor(
                classNode->hasParentClass(), place.of(*classNode, {"NoArgsConstructor"})));
            ++constructorsSynthesized;
        }

        // --- @AllArgsConstructor ---
        if (wantAllArgs)
        {
            auto ptypes = LombokPolicy::toParameterTypes(allFields);
            if (!LombokPolicy::hasConstructorWithSignature(classNode, ptypes))
            {
                classNode->addConstructor(LombokCodegen::buildAllArgsConstructor(
                    inherited, own, place.of(*classNode, {"AllArgsConstructor"})));
                ++constructorsSynthesized;
            }
        }

        // --- @Builder ---
        if (wantBuilder)
        {
            const auto at = place.of(*classNode, {"Builder"});
            // build() calls the all-args constructor; ensure it exists.
            auto ptypes = LombokPolicy::toParameterTypes(allFields);
            if (!LombokPolicy::hasConstructorWithSignature(classNode, ptypes))
            {
                classNode->addConstructor(
                    LombokCodegen::buildAllArgsConstructor(inherited, own, at));
                ++constructorsSynthesized;
            }

            if (!LombokPolicy::hasMethod(classNode, "builder", 0))
            {
                classNode->addMethod(LombokBuilderCodegen::buildBuilderFactory(classNode, at));
                ++methodsSynthesized;
            }

            const std::string builderName =
                LombokBuilderCodegen::builderClassName(classNode->getClassName());
            const bool exists = registry.find(builderName) != registry.end() ||
                                queuedBuilders.find(builderName) != queuedBuilders.end();
            if (!exists)
            {
                newClasses.push_back(
                    LombokBuilderCodegen::buildBuilderClass(classNode, allFields, place, at));
                queuedBuilders.insert(builderName);
                ++builderClassesSynthesized;
            }
        }
    }

    std::unique_ptr<ASTNode> LombokSynthesisPass::optimize(
        std::unique_ptr<ASTNode> node,
        base::OptimizationContext& context)
    {
        methodsSynthesized = 0;
        constructorsSynthesized = 0;
        builderClassesSynthesized = 0;
        transformationCount = 0;

        auto startTime = std::chrono::high_resolution_clock::now();

        auto* program = dynamic_cast<ProgramNode*>(node.get());
        if (!program)
        {
            executionTime = std::chrono::milliseconds(0);
            return node;
        }

        // MYT-652: the classes of imported modules too (they were never
        // synthesized: an imported @Data class had no getters).
        const auto programs = ast::utils::collectProgramClosure(program);
        ClassRegistry registry = buildClassRegistry(programs);
        std::unordered_set<std::string> queuedBuilders;
        const shared::GeneratedCodePlace place(context.getConfig().isGeneratedCodePositioned());

        for (auto* module : programs)
        {
            std::vector<std::unique_ptr<ASTNode>> newClasses;
            for (auto* classNode : parentsFirst(*module))
            {
                processClass(classNode, registry, *context.getEnvironment(), place, newClasses, queuedBuilders);
            }

            // Append companion builder classes after the walk (iterator
            // safety), to the module that declares their class: it is compiled
            // and registered with that module.
            for (auto& cls : newClasses)
            {
                module->addStatement(std::move(cls));
            }
        }

        auto endTime = std::chrono::high_resolution_clock::now();
        executionTime = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
        transformationCount = methodsSynthesized + constructorsSynthesized + builderClassesSynthesized;

        if (transformationCount > 0)
        {
            context.setModified(true);
        }

        return node;
    }

    std::string LombokSynthesisPass::getDescription() const
    {
        return "Lombok Synthesis: auto-generates getters/setters, toString, "
               "constructors, and builder classes from @Data/@Getter/@Setter/"
               "@ToString/@NoArgsConstructor/@AllArgsConstructor/@Builder marker "
               "annotations. equals/hashCode are delegated to the downstream "
               "StructuralEqualitySynthesis pass.";
    }

    void LombokSynthesisPass::reportMetrics(OptimizationResult& result) const
    {
        PassMetrics metrics(
            getName(),
            transformationCount,
            executionTime,
            transformationCount > 0);
        result.addPassMetrics(metrics);
    }

    void LombokSynthesisPass::reset()
    {
        methodsSynthesized = 0;
        constructorsSynthesized = 0;
        builderClassesSynthesized = 0;
        transformationCount = 0;
        executionTime = std::chrono::milliseconds(0);
    }
}
