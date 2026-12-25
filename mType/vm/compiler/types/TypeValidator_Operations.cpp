#include "TypeValidator.hpp"
#include <cstddef>
#include <optional>
#include <unordered_set>
#include <vector>
#include "SupertypeProjector.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../constants/StdlibContract.hpp"

namespace vm::compiler::types
{
    namespace stdlib = ::constants::stdlib;

    std::string TypeValidator::findIterableInInterfaceHierarchy(
        const std::string& interfaceName,
        std::unordered_set<std::string>& visited
    ) const
    {
        std::string baseInterfaceName = stripGenericParameters(interfaceName);
        if (visited.count(baseInterfaceName)) {
            return "";
        }
        visited.insert(baseInterfaceName);

        if (baseInterfaceName == stdlib::iterable::NAME) {
            // "FOUND" marker — caller extracts element type from the collection class.
            return "FOUND";
        }

        auto interfaceDef = environment->findInterface(baseInterfaceName);
        if (interfaceDef) {
            const auto& extendedInterfaces = interfaceDef->getExtendedInterfaces();
            for (const auto& extendedInterface : extendedInterfaces) {
                std::string result = findIterableInInterfaceHierarchy(extendedInterface, visited);
                if (!result.empty()) {
                    return result;
                }
            }
        }

        return "";
    }

    namespace
    {
        // The first type argument of a type name, or "Object" when it has
        // none: ArrayList<String> -> String, HashMap<K,V> -> K. Only for a
        // source that cannot be viewed as Iterable<X> (a raw type).
        std::string firstTypeArgumentOrObject(const std::string& className)
        {
            size_t openBracket = className.find('<');
            size_t closeBracket = className.rfind('>');
            if (openBracket == std::string::npos || closeBracket == std::string::npos ||
                closeBracket <= openBracket) {
                return "Object";
            }

            std::string genericParams = className.substr(openBracket + 1, closeBracket - openBracket - 1);
            size_t commaPos = genericParams.find(',');
            if (commaPos == std::string::npos) {
                return genericParams;
            }

            std::string elementType = genericParams.substr(0, commaPos);
            size_t firstNonSpace = elementType.find_first_not_of(" \t");
            size_t lastNonSpace = elementType.find_last_not_of(" \t");
            if (firstNonSpace != std::string::npos && lastNonSpace != std::string::npos) {
                elementType = elementType.substr(firstNonSpace, lastNonSpace - firstNonSpace + 1);
            }
            return elementType;
        }
    }

    std::optional<std::string> TypeValidator::projectedIterableElement(const std::string& sourceType) const
    {
        auto projected = SupertypeProjector(*environment).project(sourceType, stdlib::iterable::NAME);
        if (!projected) {
            return std::nullopt;
        }
        const auto arguments = ::types::TypeSubstitutionService().extractTypeArguments(*projected);
        return arguments.empty() ? std::string("Object") : arguments.front();
    }

    void TypeValidator::requireIterableByName(
        const std::string& sourceType,
        const std::string& className,
        const ast::SourceLocation& location
    ) const
    {
        const std::string baseName = stripGenericParameters(sourceType);
        auto classDef = environment->findClass(baseName);
        // MYT-614: an interface is a for-each source too (List<Int> xs).
        const bool isInterface = !classDef && environment->findInterface(baseName) != nullptr;
        if (!classDef && !isInterface) {
            throw errors::TypeException(
                "Type error: Cannot use for-each loop on type '" + className +
                "' - class definition not found",
                location
            );
        }

        // A class: its own interfaces, then its parent's. An interface: itself.
        std::vector<std::string> candidates;
        if (isInterface) {
            candidates.push_back(baseName);
        } else {
            candidates = classDef->getImplementedInterfaces();
            // MYT-498: a generic parent ("Bag<Tag>") is registered as Bag.
            const std::string parentClassName =
                ::types::TypeConversionUtils::extractBaseTypeName(classDef->getParentClassName());
            auto parentClass = parentClassName.empty() ? nullptr : environment->findClass(parentClassName);
            if (parentClass) {
                const auto& parentInterfaces = parentClass->getImplementedInterfaces();
                candidates.insert(candidates.end(), parentInterfaces.begin(), parentInterfaces.end());
            }
        }

        for (const auto& interfaceName : candidates) {
            std::unordered_set<std::string> visited;
            if (!findIterableInInterfaceHierarchy(interfaceName, visited).empty()) {
                return;
            }
        }
        throw errors::TypeException(
            "Type error: Cannot use for-each loop on type '" + className +
            "' - it does not implement Iterable<T> interface",
            location
        );
    }

    void TypeValidator::requireLoopVariableAccepts(
        const std::string& loopVarType,
        const std::string& elementType,
        const std::string& className,
        const ast::SourceLocation& location
    ) const
    {
        std::string strippedLoopVarType = stripGenericParameters(loopVarType);
        std::string strippedElementType = stripGenericParameters(elementType);

        // An `Object` loop variable takes any element: every element of an
        // Iterable is an object.
        if (strippedLoopVarType == strippedElementType || strippedLoopVarType == "Object") {
            return;
        }
        if (!isClassCompatible(strippedElementType, strippedLoopVarType)) {
            throw errors::TypeException(
                "Type error: For-each loop variable type '" + loopVarType +
                "' is incompatible with iterator element type '" + elementType +
                "'. Collection '" + className + "' is Iterable<" + elementType + ">",
                location
            );
        }
    }

    // The source of a for-each must be an Iterable<X>, and the loop variable
    // must accept X.
    //
    // MYT-614: X is the argument of the source's Iterable supertype, found
    // through `extends` / `implements` with type arguments substituted. The
    // source used to have to be a class (`List<Int> xs` was "class definition
    // not found"), and X was the first type argument of its static type, so a
    // non-generic `Roster implements Iterable<Player>` iterated as Object and
    // a `MyList extends ArrayList<Int>` was not iterable at all.
    std::string TypeValidator::validateAndExtractIterableElementType(
        const std::string& className,
        const std::string& loopVarType,
        const ast::SourceLocation& location
    ) const
    {
        const std::string sourceType = ::types::TypeConversionUtils::stripNullable(className);

        std::string elementType;
        if (auto projected = projectedIterableElement(sourceType)) {
            // MYT-499: the element of an `Iterable<Apple?>` is typed Apple.
            // Whether it may be null is foreachSource::requireNonNullElement's.
            elementType = ::types::TypeConversionUtils::stripNullable(*projected);
        } else {
            // A raw generic type (`ArrayList` without arguments) has no
            // projection; it keeps the by-name rules.
            requireIterableByName(sourceType, className, location);
            elementType = firstTypeArgumentOrObject(sourceType);
        }

        requireLoopVariableAccepts(loopVarType, elementType, className, location);
        return elementType;
    }
}
