#include "AnnotationValidator.hpp"
#include <cstddef>
#include "AnnotationUsageValidator.hpp"
#include "../errors/InheritanceException.hpp"
#include "../errors/TypeException.hpp"
#include "../environment/registry/InterfaceDefinition.hpp"
#include "../environment/registry/InterfaceRegistry.hpp"
#include "../environment/registry/OverrideSignature.hpp"
#include "../types/TypeConversionUtils.hpp"
#include <sstream>
#include <unordered_set>
#include <vector>

namespace validation
{
    namespace
    {
        // Whether an interface of the clause (`implements` or `extends`), or
        // one above it, declares the method. An interface's overloads differ
        // in their parameter count (MYT-581).
        bool isDeclaredByInterface(const std::vector<std::string>& clause, const std::string& methodName,
                                   size_t parameterCount, const Environment& environment)
        {
            std::unordered_set<std::string> seen;
            std::vector<std::string> pending = clause;
            while (!pending.empty())
            {
                const std::string name = ::types::TypeConversionUtils::extractBaseTypeName(pending.back());
                pending.pop_back();
                const auto declaring = environment.findInterface(name);
                if (!declaring || !seen.insert(name).second) continue;
                if (declaring->findMethod(methodName, parameterCount)) return true;
                const auto& above = declaring->getExtendedInterfaces();
                pending.insert(pending.end(), above.begin(), above.end());
            }
            return false;
        }
    }

    void AnnotationValidator::validateClassAnnotations(
        std::shared_ptr<ClassDefinition> classDefinition,
        std::shared_ptr<Environment> environment)
    {
        if (!classDefinition || !environment)
        {
            return;
        }

        // First pass: run the typed usage validator on every annotation present
        // on this class and on every method. Catches unknown annotations,
        // wrong-type/missing/unknown params, and fills in defaults so the
        // built-in validators below see a complete value set.
        checkNoDuplicateAnnotations(classDefinition->getAnnotations(), "class");
        for (const auto& annotation : classDefinition->getAnnotations())
        {
            AnnotationUsageValidator::validate(
                annotation, environment, annotation->getLocation(),
                AnnotationHostKind::CLASS);
        }
        for (const auto& [methodName, methodOverloads] : classDefinition->getInstanceMethods())
        {
            for (const auto& methodDef : methodOverloads)
            {
                checkNoDuplicateAnnotations(methodDef->getAnnotations(), "method");
                for (const auto& ann : methodDef->getAnnotations())
                {
                    AnnotationUsageValidator::validate(
                        ann, environment, ann->getLocation(),
                        AnnotationHostKind::METHOD);
                }
            }
        }
        for (const auto& [methodName, methodOverloads] : classDefinition->getStaticMethods())
        {
            for (const auto& methodDef : methodOverloads)
            {
                checkNoDuplicateAnnotations(methodDef->getAnnotations(), "method");
                for (const auto& ann : methodDef->getAnnotations())
                {
                    AnnotationUsageValidator::validate(
                        ann, environment, ann->getLocation(),
                        AnnotationHostKind::METHOD);
                }
            }
        }
        for (const auto& ctorDef : classDefinition->getConstructors())
        {
            if (!ctorDef) continue;
            checkNoDuplicateAnnotations(ctorDef->getAnnotations(), "constructor");
            for (const auto& ann : ctorDef->getAnnotations())
            {
                AnnotationUsageValidator::validate(
                    ann, environment, ann->getLocation(),
                    AnnotationHostKind::CONSTRUCTOR);
            }
        }
        for (const auto& [fieldName, fieldDef] : classDefinition->getInstanceFields())
        {
            if (!fieldDef) continue;
            checkNoDuplicateAnnotations(fieldDef->getAnnotations(), "field");
            for (const auto& ann : fieldDef->getAnnotations())
            {
                AnnotationUsageValidator::validate(
                    ann, environment, ann->getLocation(),
                    AnnotationHostKind::FIELD);
            }
        }
        for (const auto& [fieldName, fieldDef] : classDefinition->getStaticFields())
        {
            if (!fieldDef) continue;
            checkNoDuplicateAnnotations(fieldDef->getAnnotations(), "field");
            for (const auto& ann : fieldDef->getAnnotations())
            {
                AnnotationUsageValidator::validate(
                    ann, environment, ann->getLocation(),
                    AnnotationHostKind::FIELD);
            }
        }

        // Parameter-level annotations: the usage validator checks @Target against HostKind::PARAMETER.
        auto validateParamAnnotations = [&](const auto& perParam)
        {
            validateParameterAnnotations(perParam, environment);
        };
        for (const auto& [methodName, methodOverloads] : classDefinition->getInstanceMethods())
        {
            for (const auto& methodDef : methodOverloads)
            {
                if (!methodDef) continue;
                for (const auto& perParam : methodDef->getParameterAnnotations())
                {
                    validateParamAnnotations(perParam);
                }
            }
        }
        for (const auto& [methodName, methodOverloads] : classDefinition->getStaticMethods())
        {
            for (const auto& methodDef : methodOverloads)
            {
                if (!methodDef) continue;
                for (const auto& perParam : methodDef->getParameterAnnotations())
                {
                    validateParamAnnotations(perParam);
                }
            }
        }
        for (const auto& ctorDef : classDefinition->getConstructors())
        {
            if (!ctorDef) continue;
            for (const auto& perParam : ctorDef->getParameterAnnotations())
            {
                validateParamAnnotations(perParam);
            }
        }

        if (auto scriptAnnotation = classDefinition->getAnnotation("Script"))
        {
            SourceLocation location = scriptAnnotation->getLocation();
            validateScriptAnnotation(classDefinition, location);
        }

        if (auto entryPointAnnotation = classDefinition->getAnnotation("EntryPoint"))
        {
            SourceLocation location = entryPointAnnotation->getLocation();
            validateEntryPointAnnotation(classDefinition, location);
        }

        if (auto builderAnnotation = classDefinition->getAnnotation("Builder"))
        {
            validateBuilderAnnotation(*classDefinition, builderAnnotation->getLocation());
        }

        std::shared_ptr<ClassDefinition> parentClass = nullptr;
        if (classDefinition->hasParentClass())
        {
            auto classRegistry = environment->getClassRegistry();
            if (classRegistry)
            {
                parentClass = classRegistry->findClass(classDefinition->getParentClassName());
            }
        }

        for (const auto& [methodName, methodOverloads] : classDefinition->getInstanceMethods())
        {
            for (const auto& methodDef : methodOverloads)
            {
                if (methodDef->hasAnnotation("Override"))
                {
                    validateOverrideAnnotation(
                        methodDef.get(),
                        classDefinition,
                        environment,
                        methodDef->getSourceLocation()
                    );
                }

                if (auto throwAnnotation = methodDef->getAnnotation("Throw"))
                {
                    validateThrowAnnotation(
                        throwAnnotation,
                        environment,
                        methodDef->getSourceLocation()
                    );
                }
            }
        }

        for (const auto& [methodName, methodOverloads] : classDefinition->getStaticMethods())
        {
            for (const auto& methodDef : methodOverloads)
            {
                if (auto throwAnnotation = methodDef->getAnnotation("Throw"))
                {
                    validateThrowAnnotation(
                        throwAnnotation,
                        environment,
                        methodDef->getSourceLocation()
                    );
                }
            }
        }
    }

    void AnnotationValidator::validateOverrideAnnotation(
        const MethodDefinition* method,
        std::shared_ptr<ClassDefinition> containingClass,
        std::shared_ptr<Environment> environment,
        const SourceLocation& location)
    {
        if (!method || !containingClass || !environment)
        {
            return;
        }

        bool foundMatchingMethod =
            runtimeTypes::klass::OverrideSignature::findOverridden(*method, *containingClass) != nullptr;

        if (!foundMatchingMethod)
        {
            // Without the implicit `this`.
            size_t parameterCount = method->getParameters().size();
            if (!method->isStatic() && parameterCount > 0)
            {
                parameterCount--;
            }
            foundMatchingMethod = isDeclaredByInterface(containingClass->getImplementedInterfaces(),
                                                        method->getName(), parameterCount, *environment);
        }

        if (!foundMatchingMethod)
        {
            std::string errorMsg = generateOverrideErrorMessage(
                method->getName(),
                containingClass->getName()
            );
            throw InheritanceException(errorMsg, location);
        }
    }

    std::string AnnotationValidator::generateOverrideErrorMessage(
        const std::string& methodName,
        const std::string& className)
    {
        std::ostringstream oss;
        oss << "Method '" << methodName << "' in class '" << className
            << "' is marked with @Override but does not override any method from a parent class or interface.\n\n"
            << "Possible causes:\n"
            << "  - The method name may be misspelled\n"
            << "  - The parameter types may not match the parent method\n"
            << "  - The parent class does not have this method\n"
            << "  - The class does not implement an interface with this method\n\n"
            << "Please verify the method signature matches exactly with the parent method or interface.";
        return oss.str();
    }

    void AnnotationValidator::validateInterfaceAnnotations(
        const InterfaceDefinition& interfaceDefinition,
        std::shared_ptr<Environment> environment)
    {
        if (!environment) return;
        checkNoDuplicateAnnotations(interfaceDefinition.getAnnotations(), "interface");
        for (const auto& annotation : interfaceDefinition.getAnnotations())
        {
            if (!annotation) continue;
            const std::string& name = annotation->getName();
            if (name == "Script" || name == "EntryPoint")
            {
                throw TypeException("@" + name + " cannot be applied to interface '" +
                                    interfaceDefinition.getName() + "': it needs a class",
                                    annotation->getLocation());
            }
            AnnotationUsageValidator::validate(annotation, environment, annotation->getLocation(),
                                               AnnotationHostKind::CLASS);
        }

        // MYT-651: each method's annotations as METHOD uses and its
        // parameters' as PARAMETER uses, as a class method's are. @Throw
        // needs the classes, which register after interfaces: it is checked
        // later (InterfaceRegistrar::validateThrowAnnotations).
        for (const auto& signature : interfaceDefinition.getMethodSignatures())
        {
            checkNoDuplicateAnnotations(signature.annotations, "method");
            for (const auto& annotation : signature.annotations)
            {
                if (!annotation) continue;
                AnnotationUsageValidator::validate(annotation, environment, annotation->getLocation(),
                                                   AnnotationHostKind::METHOD);
                if (annotation->getName() == "Override")
                {
                    validateInterfaceOverride(signature, interfaceDefinition, environment,
                                              annotation->getLocation());
                }
            }
            for (const auto& perParam : signature.parameterAnnotations)
            {
                validateParameterAnnotations(perParam, environment);
            }
        }
    }

    void AnnotationValidator::validateParameterAnnotations(
        const std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>& annotations,
        const std::shared_ptr<Environment>& environment)
    {
        checkNoDuplicateAnnotations(annotations, "parameter");
        for (const auto& annotation : annotations)
        {
            if (!annotation) continue;
            AnnotationUsageValidator::validate(annotation, environment, annotation->getLocation(),
                                               AnnotationHostKind::PARAMETER);
        }
    }

    // MYT-651: an interface method marked @Override redeclares a method of an
    // interface it extends, directly or not: the same name and parameter
    // count (MYT-581: an interface's overloads differ in count). The parents
    // are registered before the interface (InterfaceRegistrar).
    void AnnotationValidator::validateInterfaceOverride(
        const MethodSignature& signature,
        const InterfaceDefinition& interfaceDefinition,
        const std::shared_ptr<Environment>& environment,
        const SourceLocation& location)
    {
        if (isDeclaredByInterface(interfaceDefinition.getExtendedInterfaces(), signature.name,
                                  signature.parameters.size(), *environment))
        {
            return;
        }
        std::ostringstream oss;
        oss << "Method '" << signature.name << "' in interface '" << interfaceDefinition.getName()
            << "' is marked with @Override but no interface it extends declares '" << signature.name
            << "' with " << signature.parameters.size() << " parameter(s).";
        throw InheritanceException(oss.str(), location);
    }

    void AnnotationValidator::checkNoDuplicateAnnotations(
        const std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>& annotations,
        const char* hostKindLabel)
    {
        std::unordered_set<std::string> seen;
        for (const auto& ann : annotations)
        {
            if (!ann) continue;
            const std::string& name = ann->getName();
            if (!seen.insert(name).second)
            {
                std::ostringstream oss;
                oss << "Duplicate annotation '@" << name << "' on " << hostKindLabel
                    << " — the same annotation cannot be applied more than once.";
                throw TypeException(oss.str(), ann->getLocation());
            }
        }
    }
}
