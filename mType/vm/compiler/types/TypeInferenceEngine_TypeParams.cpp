#include "TypeInferenceEngine.hpp"
#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "SupertypeProjector.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::types
{
    using ::types::TypeConversionUtils;

    std::vector<std::string> TypeInferenceEngine::namesOf(const std::vector<ast::GenericTypeParameter>& parameters)
    {
        std::vector<std::string> names;
        names.reserve(parameters.size());
        for (const auto& parameter : parameters)
        {
            names.push_back(parameter.name);
        }
        return names;
    }

    std::vector<std::string> TypeInferenceEngine::typeParametersOf(const std::string& typeName) const
    {
        if (typeName.empty() || !environment)
        {
            return {};
        }
        if (const auto classDef = environment->findClass(typeName))
        {
            return namesOf(classDef->getGenericParameters());
        }
        const auto interfaceDef = environment->findInterface(typeName);
        return interfaceDef ? namesOf(interfaceDef->getGenericParameters()) : std::vector<std::string>{};
    }

    std::optional<std::string> TypeInferenceEngine::typeSeenByCaller(
        const DeclaredMember& member, const std::string& receiverType,
        const std::vector<std::string>& typeArguments) const
    {
        std::unordered_map<std::string, std::string> bindings;
        std::vector<std::string> open = typeParametersOf(member.ownerType);
        if (!open.empty())
        {
            if (auto bound = SupertypeProjector(*environment).ownerBindings(withOwnTypeArguments(receiverType),
                                                                            member.ownerType))
            {
                bindings = std::move(*bound);
                open.clear();
            }
        }
        const bool typeArgumentsFit = typeArguments.size() == member.typeParameters.size();
        for (size_t i = 0; i < member.typeParameters.size(); ++i)
        {
            if (typeArgumentsFit)
            {
                bindings[member.typeParameters[i]] = typeArguments[i];
            }
            else
            {
                open.push_back(member.typeParameters[i]);
            }
        }
        if (mentionsAny(member.type, open))
        {
            return std::nullopt;
        }
        return bindings.empty() ? member.type
                                : ::types::TypeSubstitutionService().resolveGenericType(member.type, bindings);
    }

    std::string TypeInferenceEngine::withOwnTypeArguments(const std::string& receiverType) const
    {
        const std::string receiver = TypeConversionUtils::stripNullable(receiverType);
        if (!currentClassNode || receiver != currentClassNode->getClassName() ||
            currentClassNode->getGenericParameters().empty())
        {
            return receiver;
        }
        std::string arguments;
        for (const auto& parameter : currentClassNode->getGenericParameters())
        {
            arguments += (arguments.empty() ? "" : ",") + parameter.name;
        }
        return receiver + "<" + arguments + ">";
    }

    bool TypeInferenceEngine::mentionsAny(const std::string& typeName, const std::vector<std::string>& names)
    {
        const auto identifiers = TypeConversionUtils::typeIdentifiers(typeName);
        return std::any_of(identifiers.begin(), identifiers.end(), [&names](const std::string& identifier) {
            return std::find(names.begin(), names.end(), identifier) != names.end();
        });
    }

    bool TypeInferenceEngine::returnsOwnTypeParameter(const bytecode::BytecodeProgram::FunctionMetadata* metadata)
    {
        if (!metadata)
        {
            return false;
        }
        std::string base = TypeConversionUtils::stripNullable(metadata->returnType);
        if (TypeConversionUtils::hasArraySuffix(base))
        {
            base.resize(base.size() - 2);
        }
        const auto& parameters = metadata->genericTypeParameters;
        return std::find(parameters.begin(), parameters.end(), base) != parameters.end();
    }

    value::ValueType TypeInferenceEngine::valueTypeOfName(const std::string& typeName)
    {
        const std::string name = TypeConversionUtils::stripNullable(typeName);
        if (name == "int") return value::ValueType::INT;
        if (name == "float") return value::ValueType::FLOAT;
        if (name == "string") return value::ValueType::STRING;
        if (name == "bool") return value::ValueType::BOOL;
        if (name.empty() || name == "void") return value::ValueType::VOID;
        const bool isArray = TypeConversionUtils::hasArraySuffix(name) || name.rfind("Array<", 0) == 0;
        return isArray ? value::ValueType::ARRAY : value::ValueType::OBJECT;
    }
}
