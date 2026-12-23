#include "JsonDeserializer.hpp"
#include <algorithm>
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>
#include "../environment/registry/ClassDefinition.hpp"
#include "../environment/registry/FieldDefinition.hpp"
#include "../types/TypeConversionUtils.hpp"
#include "../types/TypeSubstitutionService.hpp"
#include "../types/UnifiedType.hpp"
#include "../value/ObjectInstance.hpp"
#include "../vm/compiler/types/SupertypeProjector.hpp"
#include "../vm/runtime/utils/CastCompatibility.hpp"
#include "../vm/runtime/utils/RuntimeSubtypeChecker.hpp"

namespace json
{
    namespace
    {
        using runtimeTypes::klass::ClassDefinition;
        using ::types::TypeConversionUtils;
        using ::types::TypeSubstitutionService;

        // "A,B" of type arguments or parameter names.
        template<typename Items, typename NameOf>
        std::string commaSeparated(const Items& items, NameOf nameOf)
        {
            std::string list;
            for (const auto& item : items)
            {
                if (!list.empty()) list += ",";
                list += nameOf(item);
            }
            return list;
        }

        // `type` as convertToFieldType reads it, without its own `?`: "int[]"
        // for an array (its name is only "Array"), "Duo<Int,Item?>".
        std::string spellingOf(const ::types::UnifiedType& type)
        {
            if (type.isArray())
            {
                const auto element = type.getElementType();
                return (element ? spellingOf(*element) : "Object") + "[]";
            }
            const std::string name = TypeConversionUtils::stripNullable(type.getName());
            const auto& arguments = type.getTypeArguments();
            if (arguments.empty()) return name;
            return name + "<" + commaSeparated(arguments, [](const auto& argument)
            {
                return argument ? spellingOf(*argument) + (argument->isNullable() ? "?" : "") : "Object";
            }) + ">";
        }

        // What `classDef`'s extends clauses give the type parameter
        // `parameter` of its ancestor `owner`; `parameter` itself when they
        // do not say.
        std::string boundByExtendsClauses(const ClassDefinition& classDef,
                                          const ClassDefinition& owner,
                                          const std::string& parameter)
        {
            const auto levels = classDef.ancestorTypeBindings();
            size_t level = 0;
            for (auto parent = classDef.getParentClass(); parent && level < levels.size();
                 parent = parent->getParentClass(), ++level)
            {
                if (parent.get() != &owner) continue;
                const auto bound = levels[level].find(parameter);
                return bound != levels[level].end() ? bound->second : parameter;
            }
            return parameter;
        }

        bool isParameterOf(const ClassDefinition& cls, const std::string& name)
        {
            const auto& parameters = cls.getGenericParameters();
            return std::any_of(parameters.begin(), parameters.end(),
                               [&](const auto& parameter) { return parameter.name == name; });
        }

        // The type arguments `cls` has when it is viewed as `supertype`, written
        // with its own parameters: {T} for ArrayList as List. Empty when it is
        // no such type.
        std::vector<std::string> argumentsAs(const ClassDefinition& cls, const std::string& supertype,
                                             const environment::Environment& environment)
        {
            const std::string self = cls.getName() + "<" +
                commaSeparated(cls.getGenericParameters(), [](const auto& parameter) { return parameter.name; }) + ">";
            const auto view = vm::compiler::types::SupertypeProjector(environment).project(self, supertype);
            return view ? TypeSubstitutionService().extractTypeArguments(*view) : std::vector<std::string>{};
        }
    }

    void JsonDeserializer::bindTypeArguments(
        const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& instance,
        const std::shared_ptr<JsonValue>& json,
        const std::string& declaredType)
    {
        if (json->hasProperty("__generics"))
        {
            const auto generics = json->getProperty("__generics");
            if (!generics || !generics->isObject()) return;
            for (const auto& [param, typeVal] : generics->asObject())
            {
                if (typeVal && typeVal->isString()) instance->setGenericTypeBinding(param, typeVal->asString());
            }
            return;
        }

        const auto classDef = instance->getClassDefinition();
        const auto declared = TypeSubstitutionService().extractTypeArguments(declaredType);
        if (declared.empty() || !classDef->isGeneric()) return;

        const std::string base = TypeConversionUtils::extractBaseTypeName(declaredType);
        const auto seen = argumentsAs(*classDef, base, *environment);
        for (size_t i = 0; i < seen.size() && i < declared.size(); ++i)
        {
            // An argument that is itself an unbound type parameter says nothing.
            if (!isParameterOf(*classDef, seen[i]) || vm::runtime::utils::CastCompatibility::hasUnknownTypeArguments(
                                                          base + "<" + declared[i] + ">", environment.get()))
            {
                continue;
            }
            instance->setGenericTypeBinding(seen[i], declared[i]);
        }
    }

    std::string JsonDeserializer::resolveFieldType(
        const std::shared_ptr<runtimeTypes::klass::FieldDefinition>& field,
        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& owner,
        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
        const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& instance)
    {
        const std::string type = resolveFieldTypeFromDef(field);
        if (!owner->isGeneric()) return type;

        // MYT-661: an ancestor's parameter is named by the extends clauses
        // first (`QH extends Holder<Q>`), then by the instance's bindings.
        const TypeSubstitutionService substitution;
        std::unordered_map<std::string, std::string> arguments;
        for (const auto& parameter : owner->getGenericParameters())
        {
            const std::string named = owner == classDef
                ? parameter.name : boundByExtendsClauses(*classDef, *owner, parameter.name);
            arguments[parameter.name] = substitution.resolveGenericType(named, instance->getGenericTypeBindings());
        }
        const std::string bound = TypeConversionUtils::stripNullable(substitution.resolveGenericType(type, arguments));

        // Nothing binds the parameter: the elements are read as an Object[]'s.
        if (!bound.ends_with("[]")) return bound;
        const std::string element = TypeConversionUtils::arrayElementTypeName(bound);
        const bool unbound = isParameterOf(*owner, element) || isParameterOf(*classDef, element);
        return unbound ? "Object" + bound.substr(element.size()) : bound;
    }

    void JsonDeserializer::requireFits(const std::string& typeName, const std::string& targetType,
                                       const std::string& context) const
    {
        const std::string source = TypeConversionUtils::extractBaseTypeName(typeName);
        const std::string target = TypeConversionUtils::extractBaseTypeName(targetType);
        // An unknown class is reported when it is built; an unknown target is
        // a type parameter nothing binds, which any object fits.
        if (source == target || target == "Object" || !environment->findClass(source) ||
            !(environment->findClass(target) || environment->findInterface(target)))
        {
            return;
        }
        if (!vm::runtime::utils::RuntimeSubtypeChecker::isSubtype(source, target, environment.get()))
        {
            throwTypeMismatch(source, target, context);
        }
    }

    std::string JsonDeserializer::resolveFieldTypeFromDef(
        const std::shared_ptr<runtimeTypes::klass::FieldDefinition>& field)
    {
        auto uType = field->getUnifiedType();
        if (uType)
            return spellingOf(*uType);
        return valueTypeToString(field->getType());
    }

    std::string JsonDeserializer::valueTypeToString(value::ValueType type)
    {
        switch (type)
        {
            case value::ValueType::INT:    return "int";
            case value::ValueType::FLOAT:  return "float";
            case value::ValueType::BOOL:   return "bool";
            case value::ValueType::STRING: return "string";
            case value::ValueType::OBJECT: return "Object";
            case value::ValueType::ARRAY:  return "Object[]";
            default: return "Object";
        }
    }
}
