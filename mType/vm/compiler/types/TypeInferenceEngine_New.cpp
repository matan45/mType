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
        const auto classDef = DiamondSpelling::isDiamond(written) && typeValidator
            ? environment->findClass(::types::TypeConversionUtils::extractBaseTypeName(written)) : nullptr;
        if (!classDef || classDef->getGenericParameters().empty())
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

    std::vector<std::string> TypeInferenceEngine::typesMadeByBest(
        const ast::NewNode& created, const runtimeTypes::klass::ClassDefinition& classDef) const
    {
        const auto& arguments = created.getArguments();
        const std::string caller = currentClassNode ? currentClassNode->getClassName() : "";
        auto constructors = overload::AccessibleOverloads(*environment, caller).among(
            overload::ConstructorRanking::withParameterCount(classDef, arguments.size()), classDef.getName());
        if (constructors.empty())
        {
            constructors.push_back(nullptr);  // the default one
        }
        const auto argumentTypes = constructors.size() > 1 ? inferArgumentParameterTypes(arguments)
                                                           : std::vector<value::ParameterType>{};
        std::vector<std::pair<std::string, overload::CandidateMatch>> made;
        for (const auto* constructor : constructors)
        {
            const overload::DiamondCallee callee(*environment, classDef, constructor);
            const auto said = saidByArguments(arguments, callee.asFunction(), created.getLocation(), true);
            if (!said)
            {
                continue;  // It does not take them.
            }
            const auto typeArguments = callee.typeArguments(*said);
            overload::CandidateMatch match;
            if (constructors.size() > 1)
            {
                const auto open = openTypeParametersOf(classDef, typeArguments);
                const auto ranked = overload::ConstructorRanking(*environment, typeArguments, open)
                                        .bestOf({constructor}, argumentTypes);
                if (ranked.empty())
                {
                    continue;
                }
                match = ranked.front().match;
            }
            made.emplace_back(callee.typeOf(typeArguments), std::move(match));
        }
        std::vector<std::string> types;
        for (const auto& best : overload::CandidateMatch::unbeaten(
                 made, [](const auto& one) -> const overload::CandidateMatch& { return one.second; }))
        {
            types.push_back(best.first);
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
