#include "AnnotationValidator.hpp"
#include <cstddef>
#include "AnnotationUsageValidator.hpp"
#include "../analysis/OverrideClaimCheck.hpp"
#include "../errors/InheritanceException.hpp"
#include "../errors/TypeException.hpp"
#include "../environment/registry/InterfaceDefinition.hpp"
#include "../environment/registry/InterfaceRegistry.hpp"
#include <sstream>
#include <unordered_set>
#include <vector>

namespace validation
{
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

        if (const auto error = ::analysis::OverrideClaimCheck::ofMethod(
                *environment, ::analysis::AbstractMethodCheck::linkedChain(containingClass), *method, location))
        {
            throw *error;
        }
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
    // types. The parents are registered before the interface (InterfaceRegistrar).
    void AnnotationValidator::validateInterfaceOverride(
        const MethodSignature& signature,
        const InterfaceDefinition& interfaceDefinition,
        const std::shared_ptr<Environment>& environment,
        const SourceLocation& location)
    {
        if (const auto error =
                ::analysis::OverrideClaimCheck::ofSignature(*environment, interfaceDefinition, signature, location))
        {
            throw *error;
        }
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
