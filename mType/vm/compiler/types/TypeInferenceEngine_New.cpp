#include "TypeInferenceEngine.hpp"
#include <algorithm>
#include <utility>
#include "DiamondSpelling.hpp"
#include "../overload/AccessibleOverloads.hpp"
#include "../overload/ConstructorRanking.hpp"
#include "../overload/DiamondCallee.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"

// MYT-752: the type of `new K<>(...)`.
namespace vm::compiler::types
{
    std::string TypeInferenceEngine::inferNewClassName(ast::NewNode* created) const
    {
        const std::string& written = created->getClassName();
        const auto classDef = typeValidator ? diamondClass(created) : nullptr;
        if (!classDef)
        {
            return written;
        }
        if (resolvedTypes)
        {
            if (const auto compiled = resolvedTypes->find(created); compiled != resolvedTypes->end())
            {
                return compiled->second;
            }
        }
        return answerOnce(created, &Answers::created, [&]() -> std::string {
            const auto types = typesMadeByBest(*created, *classDef);
            const bool isKnown = !types.empty() &&
                std::all_of(types.begin(), types.end(), [&](const std::string& type) { return type == types.front(); });
            return isKnown ? types.front() : written;
        });
    }

    std::vector<const runtimeTypes::klass::ConstructorDefinition*> TypeInferenceEngine::constructorsFor(
        const ast::NewNode& created, const runtimeTypes::klass::ClassDefinition& classDef) const
    {
        const std::string caller = currentClassNode ? currentClassNode->getClassName() : "";
        auto constructors = overload::AccessibleOverloads(*environment, caller).among(
            overload::ConstructorRanking::withParameterCount(classDef, created.getArguments().size()),
            classDef.getName());
        if (constructors.empty())
        {
            constructors.push_back(nullptr);  // the default one
        }
        return constructors;
    }

    std::vector<std::string> TypeInferenceEngine::typesMadeByBest(
        const ast::NewNode& created, const runtimeTypes::klass::ClassDefinition& classDef) const
    {
        const auto& arguments = created.getArguments();
        const auto constructors = constructorsFor(created, classDef);
        const auto argumentTypes = constructors.size() > 1 ? inferArgumentParameterTypes(arguments)
                                                           : std::vector<value::ParameterType>{};
        std::unordered_map<const runtimeTypes::klass::ConstructorDefinition*, std::string> made;
        std::vector<overload::ConstructorRanking::Ranked> candidates;
        for (const auto* constructor : constructors)
        {
            const overload::DiamondCallee callee(*environment, classDef, constructor);
            const auto said = saidByArguments(arguments, callee.asFunction(), created.getLocation(), true);
            if (!said)
            {
                continue;  // It does not take them.
            }
            const auto typeArguments = callee.typeArguments(*said);
            if (constructors.size() == 1)
            {
                return {callee.typeOf(typeArguments)};
            }
            const auto open = openTypeParametersOf(classDef, typeArguments);
            for (auto& ranked : overload::ConstructorRanking(*environment, typeArguments, open)
                                    .bestOf({constructor}, argumentTypes))
            {
                candidates.push_back(std::move(ranked));
            }
            made[constructor] = callee.typeOf(typeArguments);
        }
        std::vector<std::string> types;
        for (const auto& best : overload::ConstructorRanking::unbeaten(std::move(candidates)))
        {
            types.push_back(made.at(best.constructor));
        }
        return types;
    }

    std::unordered_set<std::string> TypeInferenceEngine::openTypeParametersOf(
        const runtimeTypes::klass::ClassDefinition& classDef,
        const std::unordered_map<std::string, std::string>& typeArguments)
    {
        std::unordered_set<std::string> open;
        for (const auto& parameter : classDef.getGenericParameters())
        {
            if (!typeArguments.contains(parameter.name))
            {
                open.insert(parameter.name);
            }
        }
        return open;
    }
}
