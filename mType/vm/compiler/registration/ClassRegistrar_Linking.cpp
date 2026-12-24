#include "ClassRegistrar.hpp"
#include "../../../errors/RuntimeException.hpp"
#include "../../../errors/InheritanceException.hpp"
#include "../../../errors/AbstractClassException.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../validation/AnnotationValidator.hpp"
#include <stdexcept>
#include <unordered_set>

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

        if (classNode->hasParentClass()) validateInheritanceDepth(className, classNode->getLocation());
        if (classDef->getParentClass()) {
            ::validation::AnnotationValidator::validateClassAnnotations(classDef, environment);
        }
        if (classDef->isAbstract()) return;

        const auto unimplemented = classDef->getUnimplementedAbstractMethods();
        if (unimplemented.empty()) return;
        std::string methodList;
        for (const auto& method : unimplemented) {
            methodList += (methodList.empty() ? "" : ", ") + method;
        }
        const std::string problem = classNode->hasParentClass() ? "' must implement all abstract methods: "
                                                                : "' cannot have abstract methods: ";
        throw errors::AbstractClassException("Concrete class '" + className + problem + methodList,
                                             classNode->getLocation());
    }

    void ClassRegistrar::checkCircularInheritance(
        const std::string& className,
        const std::string& parentClassName,
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> parentDef
    ) const
    {
        std::unordered_set<std::string> visited;
        auto currentCheck = parentDef;
        int depth = 0;
        while (currentCheck) {
            std::string checkName = currentCheck->getName();
            if (depth++ > 100) {
                throw errors::RuntimeException(
                    "Circular inheritance loop detected (depth > 100): class '" + className +
                    "' cannot extend '" + parentClassName + "'"
                );
            }
            if (visited.count(checkName)) {
                throw errors::RuntimeException(
                    "Circular inheritance detected: class '" + className +
                    "' cannot extend '" + parentClassName + "'"
                );
            }
            if (checkName == className) {
                throw errors::RuntimeException(
                    "Circular inheritance detected: class '" + className +
                    "' cannot extend '" + parentClassName + "'"
                );
            }
            visited.insert(checkName);
            currentCheck = currentCheck->getParentClass();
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

    void ClassRegistrar::validateInheritanceDepth(
        const std::string& className,
        const ast::SourceLocation& location
    ) const
    {
        inheritanceValidator->validateInheritanceDepth(className, location);
    }
}
