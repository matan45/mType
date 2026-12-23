#include "AnnotationValidator.hpp"
#include <algorithm>
#include <string>
#include <unordered_set>
#include <vector>
#include "../types/TypeConversionUtils.hpp"

// MYT-719: annotations that name definitions of a library not loaded yet.
namespace validation
{
    namespace
    {
        bool hasUnloadedInterface(const std::vector<std::string>& interfaceNames, const Environment& environment,
                                  std::unordered_set<const InterfaceDefinition*>& seen)
        {
            return std::any_of(interfaceNames.begin(), interfaceNames.end(), [&](const std::string& name) {
                const auto found =
                    environment.findInterface(::types::TypeConversionUtils::extractBaseTypeName(name));
                if (!found) return true;
                return seen.insert(found.get()).second &&
                       hasUnloadedInterface(found->getExtendedInterfaces(), environment, seen);
            });
        }
    }

    bool AnnotationValidator::namesUnloadedDefinition(
        const std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>& annotations,
        const Environment& environment)
    {
        const auto registry = environment.getAnnotationRegistry();
        for (const auto& annotation : annotations)
        {
            if (!annotation) continue;
            if (registry && !registry->findAnnotation(annotation->getName())) return true;
            if (annotation->getName() != "Throw") continue;
            for (const auto& exceptionName : parseExceptionList(annotation->getParameter("exceptions")))
            {
                const auto exceptionClass = environment.findClass(exceptionName);
                if (!exceptionClass || exceptionClass->hasUnresolvedAncestor()) return true;
            }
        }
        return false;
    }

    bool AnnotationValidator::needsUnloadedDefinition(
        const ClassDefinition& classDefinition,
        const Environment& environment)
    {
        const auto unloaded = [&](const auto& declaration) {
            return declaration && namesUnloadedDefinition(declaration->getAnnotations(), environment);
        };
        const auto unloadedCallable = [&](const auto& callable) {
            if (!callable) return false;
            const auto& parameters = callable->getParameterAnnotations();
            return unloaded(callable) ||
                   std::any_of(parameters.begin(), parameters.end(),
                               [&](const auto& ofOne) { return namesUnloadedDefinition(ofOne, environment); });
        };
        const auto anyMethod = [&](const auto& methods) {
            return std::any_of(methods.begin(), methods.end(), [&](const auto& entry) {
                return std::any_of(entry.second.begin(), entry.second.end(), unloadedCallable);
            });
        };
        const auto anyField = [&](const auto& fields) {
            return std::any_of(fields.begin(), fields.end(),
                               [&](const auto& entry) { return unloaded(entry.second); });
        };

        const auto& constructors = classDefinition.getConstructors();
        std::unordered_set<const InterfaceDefinition*> seen;
        return namesUnloadedDefinition(classDefinition.getAnnotations(), environment) ||
               anyMethod(classDefinition.getInstanceMethods()) || anyMethod(classDefinition.getStaticMethods()) ||
               std::any_of(constructors.begin(), constructors.end(), unloadedCallable) ||
               anyField(classDefinition.getInstanceFields()) || anyField(classDefinition.getStaticFields()) ||
               hasUnloadedInterface(classDefinition.getImplementedInterfaces(), environment, seen);
    }
}
