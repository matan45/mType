#include "TypeValidator.hpp"
#include <algorithm>
#include <cstddef>
#include "NullableSpelling.hpp"
#include "SupertypeProjector.hpp"
#include "TypeParameterSpelling.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

// MYT-600: the shared object-assignability rule, including generic-argument
// invariance. Kept apart from TypeValidator.cpp, which owns the per-position
// entry points and their error messages.
namespace vm::compiler::types
{
    namespace
    {
        // Spaces are cosmetic ("Pair<A, B>" vs "Pair<A,B>"), and nullable type
        // arguments are not tracked by every spelling yet (MYT-596).
        std::string normalizeTypeArgument(std::string name)
        {
            name.erase(std::remove_if(name.begin(), name.end(),
                                      [](char c) { return c == ' ' || c == '?'; }),
                       name.end());
            return name;
        }

        bool isPrimitiveTypeName(const std::string& name)
        {
            return name == "int" || name == "float" || name == "bool" || name == "string";
        }
    }

    void TypeValidator::setTypeParameterOracle(std::function<bool(const std::string&)> oracle)
    {
        typeParameterOracle = std::move(oracle);
    }

    void TypeValidator::setTypeParameterBounds(std::function<std::vector<std::string>(const std::string&)> bounds)
    {
        typeParameterBounds = std::move(bounds);
    }

    bool TypeValidator::isTypeParameterInScope(const std::string& name) const
    {
        return typeParameterOracle && typeParameterOracle(name);
    }

    std::vector<std::string> TypeValidator::boundsOfTypeParameter(const std::string& name) const
    {
        return typeParameterBounds && isTypeParameterInScope(name) ? typeParameterBounds(name)
                                                                   : std::vector<std::string>{};
    }

    void TypeValidator::setTypeParameterOwner(std::function<std::string(const std::string&)> owner)
    {
        typeParameterOwner = std::move(owner);
    }

    std::string TypeValidator::typeParameterNote(const std::string& target, const std::string& source) const
    {
        using ::types::TypeConversionUtils;
        const auto targetNames = TypeConversionUtils::typeIdentifiers(target);
        const auto sourceNames = TypeConversionUtils::typeIdentifiers(source);
        const auto names = [](const auto& identifiers, const std::string& name) {
            return std::find(identifiers.begin(), identifiers.end(), name) != identifiers.end();
        };
        // `Box<T>` is no Dog whatever T is, but Box<T> and Box<Dog> differ in it.
        const bool comparesInside = (target.find('<') != std::string::npos && source.find('<') != std::string::npos) ||
            (TypeConversionUtils::hasArraySuffix(target) && TypeConversionUtils::hasArraySuffix(source));
        for (const auto* side : {&targetNames, &sourceNames})
        {
            for (const std::string& name : *side)
            {
                const bool decides = comparesInside || TypeConversionUtils::stripNullable(target) == name ||
                    TypeConversionUtils::stripNullable(source) == name;
                if (!decides || !typeParameterOwner || !isTypeParameterInScope(name) ||
                    (names(targetNames, name) && names(sourceNames, name)))
                {
                    continue;
                }
                std::string bounds;
                for (const std::string& bound : boundsOfTypeParameter(name))
                {
                    bounds += (bounds.empty() ? "" : " & ") + bound;
                }
                return " (" + name + " is a type parameter of '" + typeParameterOwner(name) + "' and may be any " +
                    (bounds.empty() ? "type" : bounds) + ")";
            }
        }
        return "";
    }

    bool TypeValidator::typeParameterWidensTo(
        const std::string& target,
        const std::string& source,
        const std::unordered_set<std::string>* calleeTypeParameters) const
    {
        if (!isTypeParameterInScope(source))
        {
            return false;
        }
        if (target == "Object")
        {
            return true;
        }
        // A bound can be another parameter (`U extends T`).
        std::vector<std::string> pending{source};
        std::unordered_set<std::string> visited{source};
        while (!pending.empty())
        {
            const std::string parameter = pending.back();
            pending.pop_back();
            for (const auto& declared : boundsOfTypeParameter(parameter))
            {
                const std::string bound = ::types::TypeConversionUtils::stripNullable(declared);
                if (bound == target)
                {
                    return true;
                }
                if (isTypeParameterInScope(bound))
                {
                    if (visited.insert(bound).second) pending.push_back(bound);
                }
                else if (classifyObjectAssignment(target, bound, calleeTypeParameters) == ObjectAssignability::Ok)
                {
                    return true;
                }
            }
        }
        return false;
    }

    TypeValidator::ObjectAssignability TypeValidator::classifyObjectAssignment(
        const std::string& target,
        const std::string& source,
        const std::unordered_set<std::string>* calleeTypeParameters) const
    {
        // Non-nullable T is always assignable to nullable T?, so strip suffix first.
        const std::string varClass = ::types::TypeConversionUtils::stripNullable(target);
        const std::string valueClass = ::types::TypeConversionUtils::stripNullable(source);

        if (varClass == valueClass || typeParameterWidensTo(varClass, valueClass, calleeTypeParameters))
        {
            return ObjectAssignability::Ok;
        }
        if ((varClass == "Array" || varClass.find("Array<") == 0) &&
            ::types::TypeConversionUtils::hasArraySuffix(valueClass))
        {
            return ObjectAssignability::Ok;
        }
        if (varClass == "Object" && ::types::TypeConversionUtils::hasArraySuffix(valueClass))
        {
            return ObjectAssignability::Ok;  // MYT-281: an array is an Object
        }
        if (::types::TypeConversionUtils::hasArraySuffix(varClass) &&
            ::types::TypeConversionUtils::hasArraySuffix(valueClass))
        {
            return classifyArrayAssignment(varClass, valueClass, calleeTypeParameters);
        }

        const std::string baseVarClass = stripGenericParameters(normalizeArrayType(varClass));
        const std::string baseValueClass = stripGenericParameters(normalizeArrayType(valueClass));
        if (!isClassCompatible(baseValueClass, baseVarClass))
        {
            return ObjectAssignability::BaseMismatch;
        }
        if (typeArgumentsConflict(varClass, valueClass, calleeTypeParameters))
        {
            return ObjectAssignability::TypeArgumentMismatch;
        }
        return ObjectAssignability::Ok;
    }

    TypeValidator::ObjectAssignability TypeValidator::classifyArrayAssignment(
        const std::string& target,
        const std::string& source,
        const std::unordered_set<std::string>* calleeTypeParameters) const
    {
        using ::types::TypeConversionUtils;
        // A `?` inside type arguments is not compared, as in typeArgumentsConflict,
        // and the one of an element (`Int?[]`) at the end.
        const std::string plainTarget = TypeConversionUtils::eraseNullableArguments(target);
        const std::string plainSource = TypeConversionUtils::eraseNullableArguments(source);
        const int targetDims = TypeConversionUtils::arrayDimensionCount(plainTarget);
        const int sourceDims = TypeConversionUtils::arrayDimensionCount(plainSource);
        const std::string targetElement =
            TypeConversionUtils::canonicalTypeName(TypeConversionUtils::arrayElementTypeName(plainTarget));
        const std::string sourceElement =
            TypeConversionUtils::canonicalTypeName(TypeConversionUtils::arrayElementTypeName(plainSource));

        // MYT-602: an element type that is not concrete (a type parameter that
        // a call leaves open, as in a `T[]` parameter) is judged like a MYT-600 generic argument: it
        // never causes a mismatch by itself. It can still stand for an array,
        // so it may absorb extra dimensions (`T[]` with T = Num[] is Num[][]),
        // but never supply missing ones.
        const bool targetConcrete = isConcreteTypeArgument(targetElement, calleeTypeParameters);
        const bool sourceConcrete = isConcreteTypeArgument(sourceElement, calleeTypeParameters);
        if (!targetConcrete || !sourceConcrete)
        {
            if (targetConcrete == sourceConcrete)
            {
                return ObjectAssignability::Ok;
            }
            const bool fits = targetConcrete ? targetDims >= sourceDims : sourceDims >= targetDims;
            return fits ? ObjectAssignability::Ok : ObjectAssignability::ArrayDimensionMismatch;
        }

        // MYT-600: the dimension count comes first; element types are compared
        // after peeling every `[]`.
        if (targetDims != sourceDims)
        {
            return ObjectAssignability::ArrayDimensionMismatch;
        }

        // MYT-137: strict array invariance. Element types must match exactly
        // (`Animal[] a = dogs` is rejected); spaces inside generic arguments
        // are cosmetic.
        if (targetElement != sourceElement || NullableSpelling::addsNullElements(target, source))
        {
            return ObjectAssignability::ArrayElementMismatch;
        }
        return ObjectAssignability::Ok;
    }

    bool TypeValidator::typeArgumentsConflict(
        const std::string& target,
        const std::string& source,
        const std::unordered_set<std::string>* calleeTypeParameters) const
    {
        ::types::TypeSubstitutionService service;
        const std::vector<std::string> targetArgs = service.extractTypeArguments(target);
        if (targetArgs.empty() || !environment)
        {
            return false; // raw or non-generic target
        }

        // View the source as the target's class: ArrayList<Num> as List<Num>.
        auto projected = SupertypeProjector(*environment).project(source, service.extractBaseTypeName(target));
        if (!projected)
        {
            return false; // raw source, diamond, or a hierarchy we cannot follow
        }
        const std::vector<std::string> sourceArgs = service.extractTypeArguments(*projected);
        if (sourceArgs.size() != targetArgs.size())
        {
            return false; // diamond `<>` or an arity error reported elsewhere
        }

        for (size_t i = 0; i < targetArgs.size(); ++i)
        {
            const std::string expected = normalizeTypeArgument(targetArgs[i]);
            const std::string actual = normalizeTypeArgument(sourceArgs[i]);
            if (expected != actual &&
                isConcreteTypeArgument(expected, calleeTypeParameters) &&
                isConcreteTypeArgument(actual, calleeTypeParameters))
            {
                return true;
            }
        }
        return false;
    }

    bool TypeValidator::isConcreteTypeArgument(
        const std::string& typeArgument,
        const std::unordered_set<std::string>* calleeTypeParameters) const
    {
        // Concrete = every name in it is a known class or interface (or a
        // primitive array element) or a type parameter in scope, and none is a
        // type parameter that the call leaves open.
        const auto identifiers = ::types::TypeConversionUtils::typeIdentifiers(typeArgument);
        for (const auto& token : identifiers)
        {
            if (calleeTypeParameters && calleeTypeParameters->count(token) > 0)
            {
                return false;
            }
            const bool known = isTypeParameterInScope(token) || isPrimitiveTypeName(token) ||
                environment->findClass(token) || environment->findInterface(token) ||
                ::types::BuiltinPromise::isNamedBy(token, environment.get());
            if (!known)
            {
                return false;
            }
        }
        return !identifiers.empty();
    }

    // MYT-612: `a == b` / `a != b` on two references compiles when both could
    // point at one object, as in Java: one type is assignable to the other,
    // one is an interface and the other a type that a subclass could make
    // implement it, or one is a type parameter, Object or of unknown class.
    // It required identical class names, so a parent-typed reference could
    // not be compared with a child-typed one.
    bool TypeValidator::referencesComparable(const std::string& left, const std::string& right) const
    {
        const std::string l = stripGenericParameters(normalizeArrayType(
            ::types::TypeConversionUtils::stripNullable(left)));
        const std::string r = stripGenericParameters(normalizeArrayType(
            ::types::TypeConversionUtils::stripNullable(right)));
        if (l.empty() || r.empty() || l == r || l == "Object" || r == "Object")
        {
            return true;
        }
        if (isTypeParameterName(l) || isTypeParameterName(r))
        {
            return true;
        }
        if (isClassCompatible(l, r) || isClassCompatible(r, l))
        {
            return true;
        }
        return interfaceMeetsOpenType(l, r) || interfaceMeetsOpenType(r, l);
    }

    bool TypeValidator::isTypeParameterName(const std::string& name) const
    {
        if (isTypeParameterInScope(name))
        {
            return true;
        }
        return TypeParameterSpelling::matches(*environment, name);
    }

    // An interface and a type that is an interface too, or a class that is
    // neither final nor a value class: some subclass could implement it.
    bool TypeValidator::interfaceMeetsOpenType(const std::string& interfaceName, const std::string& other) const
    {
        if (!environment->findInterface(interfaceName))
        {
            return false;
        }
        if (environment->findInterface(other))
        {
            return true;
        }
        const auto classDef = environment->findClass(other);
        return classDef && !classDef->isFinal() && !classDef->isValueClass();
    }
}
