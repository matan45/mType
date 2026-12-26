#include "AbstractMethodCheck.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../environment/registry/MethodDefinition.hpp"
#include <algorithm>
#include <set>

namespace analysis
{
    using runtimeTypes::klass::MethodDefinition;
    using runtimeTypes::klass::OverrideSignature;

    namespace
    {
        using ClassChain = AbstractMethodCheck::ClassChain;
        using Level = AbstractMethodCheck::Level;

        // Declared in the class of `level` itself or generated for it (@Getter, @Data).
        bool implements(const Level& level, const MethodDefinition& abstractMethod, const Level& declaring)
        {
            const auto overloads = declaring.cls->getAllInstanceMethodOverloads(abstractMethod.getName());
            const auto isImplementation = [&](const std::shared_ptr<MethodDefinition>& method) {
                return !method->isAbstract() && &abstractMethod == OverrideSignature::overriddenOf(
                    overloads, declaring.bindings, *method, level.bindings).get();
            };
            const auto declared = level.cls->getAllInstanceMethodOverloads(abstractMethod.getName());
            const auto generated = level.cls->getSyntheticInstanceMethodOverloads(abstractMethod.getName());
            return std::any_of(declared.begin(), declared.end(), isImplementation) ||
                   std::any_of(generated.begin(), generated.end(), isImplementation);
        }

        // "put", or "put(string)" when the class has several.
        std::string nameOf(const MethodDefinition& method, const Level& declaring, const ClassChain& chain)
        {
            std::set<std::string> signatures;
            for (const auto& level : chain)
            {
                for (const auto& overload : level.cls->getAllInstanceMethodOverloads(method.getName()))
                {
                    signatures.insert(OverrideSignature::exact(*overload, level.bindings));
                }
            }
            if (signatures.size() < 2) return method.getName();
            return method.getName() + "(" +
                   OverrideSignature::bind(OverrideSignature::declared(method), declaring.bindings) + ")";
        }

        std::vector<std::string> unimplementedMethods(const ClassChain& chain)
        {
            std::vector<std::string> unimplemented;
            for (auto declaring = chain.begin(); declaring != chain.end(); ++declaring)
            {
                for (const auto& [name, overloads] : declaring->cls->getInstanceMethods())
                {
                    for (const auto& method : overloads)
                    {
                        if (!method->isAbstract() || std::any_of(chain.begin(), declaring, [&](const Level& below) {
                                return implements(below, *method, *declaring);
                            }))
                        {
                            continue;
                        }
                        const std::string missing = nameOf(*method, *declaring, chain);
                        if (std::find(unimplemented.begin(), unimplemented.end(), missing) == unimplemented.end())
                        {
                            unimplemented.push_back(missing);
                        }
                    }
                }
            }
            return unimplemented;
        }

        bool declaresAbstractMethod(const Level& level)
        {
            const auto& methods = level.cls->getInstanceMethods();
            return std::any_of(methods.begin(), methods.end(), [](const auto& entry) {
                return std::any_of(entry.second.begin(), entry.second.end(),
                                   [](const auto& method) { return method->isAbstract(); });
            });
        }
    }

    AbstractMethodCheck::ClassChain AbstractMethodCheck::linkedChain(
        const std::shared_ptr<const runtimeTypes::klass::ClassDefinition>& cls)
    {
        ClassChain chain{{cls, {}}};
        const auto ancestors = cls->getInheritanceChain();
        const auto bindings = cls->ancestorTypeBindings();
        for (std::size_t i = 0; i < ancestors.size() && i < bindings.size(); ++i)
        {
            chain.push_back({ancestors[i], bindings[i]});
        }
        return chain;
    }

    std::shared_ptr<MethodDefinition> AbstractMethodCheck::overridden(const ClassChain& chain,
                                                                      const MethodDefinition& method)
    {
        for (std::size_t i = 1; i < chain.size(); ++i)
        {
            const auto overloads = chain[i].cls->getAllInstanceMethodOverloads(method.getName());
            if (auto inherited = OverrideSignature::overriddenOf(overloads, chain[i].bindings, method))
            {
                return inherited;
            }
        }
        return nullptr;
    }

    std::optional<errors::AbstractClassException> AbstractMethodCheck::check(const ClassChain& chain,
                                                                            const errors::SourceLocation& location)
    {
        const auto& cls = *chain.front().cls;
        if (cls.isAbstract()) return std::nullopt;
        const auto unimplemented = unimplementedMethods(chain);
        if (unimplemented.empty()) return std::nullopt;

        std::string message = "Concrete class '" + cls.getName() +
            (declaresAbstractMethod(chain.front()) ? "' cannot have abstract methods: "
                                                   : "' must implement all abstract methods: ");
        for (const auto& name : unimplemented)
        {
            message += (&name == &unimplemented.front() ? "" : ", ") + name;
        }
        return errors::AbstractClassException(message, cls.getName(), unimplemented, location);
    }
}
