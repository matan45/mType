#include "ParentRelinker.hpp"
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>
#include "LoadedDefinitionFacts.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../environment/registry/ClassRegistry.hpp"

namespace services
{
    namespace
    {
        using runtimeTypes::klass::ClassDefinition;
        using Definitions = std::vector<std::shared_ptr<ClassDefinition>>;
        using DefinitionSet = std::unordered_set<const ClassDefinition*>;

        Definitions registeredClasses(const environment::registry::ClassRegistry& registry)
        {
            Definitions definitions;
            for (const auto& name : registry.getAllItemNames())
            {
                if (auto definition = registry.findClass(name)) definitions.push_back(std::move(definition));
            }
            return definitions;
        }

        DefinitionSet linkMissingParents(const Definitions& definitions,
                                         const environment::registry::ClassRegistry& registry)
        {
            DefinitionSet linked;
            for (const auto& definition : definitions)
            {
                if (!definition->hasParentClass() || definition->getParentClass()) continue;
                LoadedDefinitionFacts::linkParent(*definition, definition->getParentClassName(),
                    [&registry](const std::string& name) { return registry.findClass(name); });
                if (definition->getParentClass()) linked.insert(definition.get());
            }
            return linked;
        }

        bool descendsFromAny(const ClassDefinition& definition, const DefinitionSet& ancestors)
        {
            for (const auto& ancestor : definition.getInheritanceChain())
            {
                if (ancestors.count(ancestor.get())) return true;
            }
            return false;
        }

        // These classes, or one they extend, got or lost their parent.
        void forgetInherited(const Definitions& affected, environment::registry::ClassRegistry& registry)
        {
            for (const auto& definition : affected) definition->invalidateInheritedCaches();
            registry.onParentsRelinked();
        }

        Definitions descendantsOf(const Definitions& definitions, const DefinitionSet& ancestors)
        {
            Definitions descendants;
            for (const auto& definition : definitions)
            {
                if (descendsFromAny(*definition, ancestors)) descendants.push_back(definition);
            }
            return descendants;
        }
    }

    void ParentRelinker::relink(environment::registry::ClassRegistry& registry)
    {
        const Definitions definitions = registeredClasses(registry);
        const DefinitionSet linked = linkMissingParents(definitions, registry);
        if (linked.empty()) return;

        forgetInherited(descendantsOf(definitions, linked), registry);
    }

    void ParentRelinker::unlink(environment::registry::ClassRegistry& registry, const std::string& library)
    {
        const Definitions definitions = registeredClasses(registry);
        DefinitionSet orphans;
        for (const auto& definition : definitions)
        {
            const auto parent = definition->getParentClass();
            if (parent && parent->getOrigin().library == library && definition->getOrigin().library != library)
            {
                orphans.insert(definition.get());
            }
        }
        if (orphans.empty()) return;

        const Definitions descendants = descendantsOf(definitions, orphans);
        for (const auto& definition : definitions)
        {
            if (orphans.count(definition.get())) definition->setParentClass(nullptr);
        }
        forgetInherited(descendants, registry);
    }
}
