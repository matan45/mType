#include "LibrarySymbolProvider.hpp"
#include <algorithm>
#include <cstddef>
#include <map>
#include <utility>
#include "../../ast/GenericTypeParameter.hpp"
#include "../../environment/registry/FunctionDefinition.hpp"
#include "../../environment/registry/FunctionRegistry.hpp"
#include "../../value/ParameterType.hpp"

namespace project::mtclib
{
    namespace
    {
        using FunctionMetadata = vm::bytecode::BytecodeProgram::FunctionMetadata;
        using runtimeTypes::global::FunctionDefinition;

        value::ParameterType stringToParameterType(const std::string& typeName)
        {
            if (typeName == "int") return value::ParameterType(value::ValueType::INT);
            if (typeName == "float") return value::ParameterType(value::ValueType::FLOAT);
            if (typeName == "bool") return value::ParameterType(value::ValueType::BOOL);
            if (typeName == "string") return value::ParameterType(value::ValueType::STRING);
            if (typeName == "void") return value::ParameterType(value::ValueType::VOID);
            return value::ParameterType::forClass(typeName);
        }

        value::ValueType stringToValueType(const std::string& typeName)
        {
            if (typeName == "int") return value::ValueType::INT;
            if (typeName == "float") return value::ValueType::FLOAT;
            if (typeName == "bool") return value::ValueType::BOOL;
            if (typeName == "string") return value::ValueType::STRING;
            if (typeName == "void") return value::ValueType::VOID;
            return value::ValueType::OBJECT;
        }

        std::shared_ptr<FunctionDefinition> functionStub(const std::string& name, const FunctionMetadata& funcMeta,
                                                         const std::string& libraryName)
        {
            // Build parameter list with correct ParameterType for primitives
            std::vector<std::pair<std::string, value::ParameterType>> params;
            for (size_t i = 0; i < funcMeta.parameterTypes.size(); ++i) {
                std::string pName = (i < funcMeta.parameterNames.size())
                    ? funcMeta.parameterNames[i] : "p" + std::to_string(i);
                params.emplace_back(pName, stringToParameterType(funcMeta.parameterTypes[i]));
                params.back().second.nullable = i < funcMeta.parameterNullable.size() && funcMeta.parameterNullable[i];
            }

            auto funcDef = std::make_shared<FunctionDefinition>(
                name, stringToValueType(funcMeta.returnType), funcMeta.returnType, params);
            funcDef->setIsAsync(funcMeta.isAsync);
            funcDef->setLibrary(libraryName);

            if (!funcMeta.genericTypeParameters.empty()) {
                std::vector<ast::GenericTypeParameter> genParams;
                for (const auto& gtp : funcMeta.genericTypeParameters) {
                    genParams.push_back(ast::GenericTypeParameter(gtp));
                }
                funcDef->setGenericTypeParameters(genParams);
            }
            return funcDef;
        }

        // The program's functions by the name a call uses, each overload once.
        // A top-level function is listed as "f" (one of its overloads) and as
        // "f/int" (every overload with parameters): MYT-718, only the "f" entry
        // was registered, so a call of another overload ran that one.
        std::map<std::string, std::vector<const FunctionMetadata*>> overloadsByName(
            const vm::bytecode::BytecodeProgram& program)
        {
            std::map<std::string, std::vector<const FunctionMetadata*>> overloads;
            std::vector<std::pair<std::string, const FunctionMetadata*>> bare;
            for (const auto& [name, funcMeta] : program.getFunctions()) {
                // Skip internal/compiler-generated functions
                if (name.find("__") == 0) continue;
                // A program lists the natives it was compiled against, without
                // their parameters: a stub would hide the real `print` from a
                // call outside a class, and accept no argument (MYT-721).
                if (funcMeta.isNative) continue;
                const size_t signature = name.find("::") == std::string::npos ? name.find('/') : std::string::npos;
                if (signature == std::string::npos) bare.emplace_back(name, &funcMeta);
                else overloads[name.substr(0, signature)].push_back(&funcMeta);
            }
            for (const auto& [name, funcMeta] : bare) {
                auto& listed = overloads[name];
                const bool repeated = std::any_of(listed.begin(), listed.end(), [meta = funcMeta](const auto* other) {
                    return other->parameterTypes == meta->parameterTypes;
                });
                if (!repeated) listed.push_back(funcMeta);
            }
            return overloads;
        }
    }

    void LibrarySymbolProvider::registerFunctionStubs(
        const vm::bytecode::BytecodeProgram& program,
        std::shared_ptr<environment::Environment> environment,
        const std::unordered_set<std::string>& filter,
        const std::unordered_map<std::string, std::string>& aliases,
        const std::string& libraryName)
    {
        auto functionRegistry = environment->getFunctionRegistry();
        if (!functionRegistry) return;

        for (const auto& [name, overloads] : overloadsByName(program)) {
            // Skip if not in filter (when filter is active)
            if (!filter.empty() && filter.find(name) == filter.end()) continue;
            // Skip if already registered (a name added twice would be an
            // overload, and calls to it ambiguous)
            const std::string alias = aliasOf(aliases, name);
            const bool addName = !functionRegistry->hasFunction(name);
            const bool addAlias = !alias.empty() && !functionRegistry->hasFunction(alias);
            if (!addName && !addAlias) continue;

            for (const auto* funcMeta : overloads) {
                const auto funcDef = functionStub(name, *funcMeta, libraryName);
                if (addName) functionRegistry->registerFunction(name, funcDef);
                if (addAlias) functionRegistry->registerFunction(alias, funcDef);
            }
        }
    }
}
