#include "AbstractMethodCheck.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../environment/registry/MethodDefinition.hpp"
#include <algorithm>
#include <cstddef>

namespace analysis
{
    namespace
    {
        using runtimeTypes::klass::ClassDefinition;
        using runtimeTypes::klass::MethodDefinition;

        // Without the `this` that only the compiler's definitions list.
        size_t arity(const MethodDefinition& method)
        {
            const auto& parameters = method.getParameters();
            return parameters.size() - (!parameters.empty() && parameters.front().first == "this" ? 1 : 0);
        }

        // Declared in `cls` itself or generated for it (@Getter, @Data).
        bool implements(const ClassDefinition& cls, const MethodDefinition& abstractMethod)
        {
            const auto isImplementation = [&](const std::shared_ptr<MethodDefinition>& method) {
                return !method->isAbstract() && arity(*method) == arity(abstractMethod);
            };
            const auto declared = cls.getAllInstanceMethodOverloads(abstractMethod.getName());
            const auto generated = cls.getSyntheticInstanceMethodOverloads(abstractMethod.getName());
            return std::any_of(declared.begin(), declared.end(), isImplementation) ||
                   std::any_of(generated.begin(), generated.end(), isImplementation);
        }
    }

    std::vector<std::string> AbstractMethodCheck::unimplementedMethods(const ClassChain& chain)
    {
        std::vector<std::string> unimplemented;
        for (auto declaring = chain.begin(); declaring != chain.end(); ++declaring)
        {
            for (const auto& [name, overloads] : (*declaring)->getInstanceMethods())
            {
                const bool isMissing = std::any_of(overloads.begin(), overloads.end(), [&](const auto& method) {
                    return method->isAbstract() && std::none_of(chain.begin(), declaring, [&](const auto& below) {
                        return implements(*below, *method);
                    });
                });
                if (isMissing && std::find(unimplemented.begin(), unimplemented.end(), name) == unimplemented.end())
                {
                    unimplemented.push_back(name);
                }
            }
        }
        return unimplemented;
    }

    std::optional<errors::AbstractClassException> AbstractMethodCheck::check(const ClassChain& chain,
                                                                            const errors::SourceLocation& location)
    {
        const auto& cls = *chain.front();
        if (cls.isAbstract()) return std::nullopt;
        const auto unimplemented = unimplementedMethods(chain);
        if (unimplemented.empty()) return std::nullopt;

        // Its own come first in the list.
        const auto first = cls.getAllInstanceMethodOverloads(unimplemented.front());
        const bool isOwn = std::any_of(first.begin(), first.end(), [](const auto& method) { return method->isAbstract(); });
        std::string message = "Concrete class '" + cls.getName() +
            (isOwn ? "' cannot have abstract methods: " : "' must implement all abstract methods: ");
        for (const auto& name : unimplemented)
        {
            message += (&name == &unimplemented.front() ? "" : ", ") + name;
        }
        return errors::AbstractClassException(message, cls.getName(), unimplemented, location);
    }
}
