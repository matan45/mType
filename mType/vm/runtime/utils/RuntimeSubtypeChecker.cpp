#include "RuntimeSubtypeChecker.hpp"
#include <deque>
#include <optional>
#include <unordered_set>
#include "../../compiler/types/SupertypeProjector.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        using ::types::TypeConversionUtils;
        using vm::compiler::types::SupertypeProjector;

        // The spelling two types are compared by. MYT-499: an inheritance
        // clause keeps `Sink<Apple?>`; objects and type tests do not carry a
        // type argument's `?`.
        std::string comparedName(const std::string& typeName)
        {
            return TypeConversionUtils::eraseNullableArguments(TypeConversionUtils::canonicalTypeName(typeName));
        }

        // Whether a supertype of `receiverBase` (its parent, an interface it
        // implements or extends, at any depth) is named `targetBase`.
        bool reachesThroughSupertypes(const std::string& receiverBase, const std::string& targetBase,
                                      const environment::Environment& env)
        {
            const SupertypeProjector projector(env);
            std::unordered_set<std::string> visited{receiverBase};
            std::deque<std::string> pending{receiverBase};
            while (!pending.empty())
            {
                const std::string base = std::move(pending.front());
                pending.pop_front();
                for (const auto& supertype : projector.substitutedSupertypes(base, {}))
                {
                    std::string superBase = TypeConversionUtils::extractBaseTypeName(supertype);
                    if (superBase == targetBase)
                    {
                        return true;
                    }
                    if (visited.insert(superBase).second)
                    {
                        pending.push_back(std::move(superBase));
                    }
                }
            }
            return false;
        }

        // An unloaded class is not the one its name finds now, if any: the
        // interfaces it names itself, and what is above those.
        bool unloadedReaches(const runtimeTypes::klass::ClassDefinition& classDef, const std::string& targetBase,
                             const environment::Environment& env)
        {
            const auto* level = &classDef;
            for (; level && level->isUnloaded(); level = level->getParentClass().get())
            {
                for (const auto& declared : level->getImplementedInterfaces())
                {
                    const std::string base = TypeConversionUtils::extractBaseTypeName(declared);
                    if (base == targetBase || reachesThroughSupertypes(base, targetBase, env))
                    {
                        return true;
                    }
                }
            }
            return level && reachesThroughSupertypes(level->getName(), targetBase, env);
        }

        // Raw target: the receiver's class, a superclass or an interface it
        // implements or extends, at any depth, has the target's name.
        bool reachesByName(const runtimeTypes::klass::ClassDefinition& classDef,
                           const std::string& receiverBase,
                           const std::string& targetBase,
                           const environment::Environment* env)
        {
            if (receiverBase == targetBase || classDef.isSubclassOf(targetBase))
            {
                return true;
            }
            // A class is reached only along the superclass chain checked
            // above; the interface walk below cannot produce a class name.
            if (!env || env->findClass(targetBase))
            {
                return false;
            }
            return classDef.isUnloaded() ? unloadedReaches(classDef, targetBase, *env)
                                         : reachesThroughSupertypes(receiverBase, targetBase, *env);
        }
    }

    bool RuntimeSubtypeChecker::isInstance(const runtimeTypes::klass::ClassDefinition& classDef,
                                           const std::string& receiverType,
                                           const std::string& targetType,
                                           const environment::Environment* env)
    {
        const std::string receiver = comparedName(receiverType);
        const std::string target = comparedName(targetType);
        if (receiver == target)
        {
            return true;
        }

        const std::string targetBase = TypeConversionUtils::extractBaseTypeName(target);
        if (target.find('<') == std::string::npos)
        {
            return reachesByName(classDef, TypeConversionUtils::extractBaseTypeName(receiver),
                                 targetBase, env);
        }
        if (!env)
        {
            return false;
        }
        const std::optional<std::string> projected = SupertypeProjector(*env).project(receiver, targetBase);
        return projected && comparedName(*projected) == target;
    }

    bool RuntimeSubtypeChecker::isSubtype(const std::string& sourceType,
                                          const std::string& targetType,
                                          const environment::Environment* env)
    {
        const std::string source = comparedName(sourceType);
        const std::string target = comparedName(targetType);
        if (source == target)
        {
            return true;
        }
        if (!env)
        {
            return false;
        }
        const std::string sourceBase = TypeConversionUtils::extractBaseTypeName(source);
        if (auto classDef = env->findClass(sourceBase))
        {
            return isInstance(*classDef, source, target, env);
        }
        // An interface source: only interfaces are above it (Object aside,
        // which callers decide).
        const std::string targetBase = TypeConversionUtils::extractBaseTypeName(target);
        if (target.find('<') == std::string::npos)
        {
            // A raw target accepts its own closed forms ("Holder" from "Holder<Num>").
            return sourceBase == targetBase ||
                   (!env->findClass(targetBase) && reachesThroughSupertypes(sourceBase, targetBase, *env));
        }
        const std::optional<std::string> projected = SupertypeProjector(*env).project(source, targetBase);
        return projected && comparedName(*projected) == target;
    }
}
