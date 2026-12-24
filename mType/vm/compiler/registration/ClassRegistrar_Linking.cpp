#include "ClassRegistrar.hpp"
#include "../../../analysis/AbstractMethodCheck.hpp"
#include "../../../analysis/ParentConstructorCheck.hpp"
#include "../../../errors/RuntimeException.hpp"
#include "../../../errors/InheritanceException.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../validation/AnnotationValidator.hpp"
#include "../../../constants/SecurityConstants.hpp"
#include <cstddef>
#include <stdexcept>

namespace vm::compiler::registration
{
    void ClassRegistrar::linkSingleClass(ast::ClassNode* classNode)
    {
        const std::string className = classNode->getClassName();
        auto classRegistry = environment->getClassRegistry();
        if (!classRegistry) {
            throw std::runtime_error("Class registry not available");
        }

        auto classDef = classRegistry->findClass(className);
        if (!classNode->hasParentClass()) {
            // Implicit Object parent — link it up explicitly.
            auto objectDef = classRegistry->findClass("Object");
            if (classDef && objectDef && className != "Object") classDef->setParentClass(objectDef);
            return;
        }

        std::string parentClassName = classNode->getParentClassName();

        // Strip generic args: "Container<T>" → "Container"
        size_t genericStart = parentClassName.find('<');
        std::string baseParentClassName = (genericStart != std::string::npos)
            ? parentClassName.substr(0, genericStart)
            : parentClassName;

        validateParentClassExists(baseParentClassName, classNode->getLocation());

        auto parentDef = classRegistry->findClass(baseParentClassName);
        if (!classDef || !parentDef) return;

        // Safety net for cross-file import scenarios. Parser already
        // validates same-file circular inheritance.
        checkCircularInheritance(className, parentClassName, parentDef);

        classDef->setParentClass(parentDef);

        // Map parent's generic params to concrete args: parent<T>, child
        // declares "Processor<String>" → substitution T → String.
        if (genericStart != std::string::npos) {
            parseAndStoreTypeSubstitutions(classDef, parentClassName, parentDef);
        }
    }

    void ClassRegistrar::checkLinkedClass(ast::ClassNode* classNode)
    {
        const std::string className = classNode->getClassName();
        auto classDef = environment->findClass(className);
        if (!classDef) return;

        if (classDef->isInheritanceTooDeep()) {
            throw errors::InheritanceException::tooDeep(className, classNode->getLocation());
        }
        if (classDef->getParentClass()) {
            ::validation::AnnotationValidator::validateClassAnnotations(classDef, environment);
        }

        ::analysis::AbstractMethodCheck::ClassChain chain{{classDef, {}}};
        const auto ancestors = classDef->getInheritanceChain();
        const auto bindings = classDef->ancestorTypeBindings();
        for (size_t i = 0; i < ancestors.size() && i < bindings.size(); ++i) {
            chain.push_back({ancestors[i], bindings[i]});
        }
        if (const auto error = ::analysis::AbstractMethodCheck::check(chain, classNode->getLocation())) throw *error;

        if (!classNode->hasParentClass() || !classDef->getParentClass()) return;
        const auto errors = ::analysis::ParentConstructorCheck::check(*classNode, *classDef->getParentClass());
        if (!errors.empty()) throw errors.front();
    }

    void ClassRegistrar::checkCircularInheritance(
        const std::string& className,
        const std::string& parentClassName,
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> parentDef
    ) const
    {
        // Each link is checked before it is made, so only this class can close
        // a circle. A longer one is reported as too deep (checkLinkedClass).
        size_t level = 0;
        for (auto current = parentDef; current && level <= constants::security::MAX_INHERITANCE_DEPTH;
             current = current->getParentClass(), ++level) {
            if (current->getName() == className) {
                throw errors::RuntimeException(
                    "Circular inheritance detected: class '" + className +
                    "' cannot extend '" + parentClassName + "'"
                );
            }
        }
    }

    void ClassRegistrar::validateParentClassExists(
        const std::string& parentClassName,
        const ast::SourceLocation& location
    ) const
    {
        auto classRegistry = environment->getClassRegistry();
        if (!classRegistry) {
            throw std::runtime_error("Class registry not available");
        }

        auto parentClass = classRegistry->findClass(parentClassName);
        if (!parentClass) {
            throw errors::InheritanceException(
                "Parent class '" + parentClassName + "' does not exist",
                location
            );
        }
    }
}
