#include "ParentConstructorCheck.hpp"
#include "../ast/nodes/classes/ConstructorNode.hpp"
#include "../ast/nodes/classes/SuperConstructorCallNode.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include <algorithm>
#include <optional>
#include <string>

namespace analysis
{
    namespace
    {
        // Whether the parent has constructors with that many parameters and
        // they are all private: a child class cannot call any of them.
        bool allPrivate(const runtimeTypes::klass::ClassDefinition& parent, std::optional<size_t> parameterCount)
        {
            bool found = false;
            for (const auto& constructor : parent.getConstructors())
            {
                if (parameterCount && constructor->getParameterCount() != *parameterCount) continue;
                if (constructor->getAccessModifier() != ast::AccessModifier::PRIVATE) return false;
                found = true;
            }
            return found;
        }
    }

    std::vector<errors::InheritanceException> ParentConstructorCheck::check(
        const ast::nodes::classes::ClassNode& node, const runtimeTypes::klass::ClassDefinition& parent)
    {
        const std::string& child = node.getClassName();
        const std::string& parentName = parent.getName();
        std::vector<errors::InheritanceException> found;
        if (allPrivate(parent, std::nullopt))
        {
            found.emplace_back("Class '" + child + "' cannot extend '" + parentName + "': every constructor of '" +
                                   parentName + "' is private",
                               child, parentName, node.getLocation());
            return found;
        }
        const bool hiddenDefault = allPrivate(parent, 0);
        const bool needsArguments = hiddenDefault || !parent.hasConstructorWithoutParameters();
        const std::string reason = hiddenDefault
            ? ": the constructor of '" + parentName + "' without parameters is private"
            : ": '" + parentName + "' has no constructor without parameters";

        if (needsArguments && node.getConstructors().empty())
        {
            found.emplace_back("Class '" + child + "' needs a constructor with ': super(...)'" + reason,
                               child, parentName, node.getLocation());
        }
        for (const auto& declared : node.getConstructors())
        {
            const auto* constructor = dynamic_cast<const ast::nodes::classes::ConstructorNode*>(declared.get());
            if (!constructor) continue;
            if (constructor->startsWithThisCall())
            {
                if (!constructor->hasSuperInitializer()) continue;
                found.emplace_back("The constructor of '" + child + "' starts with 'this(...)', which runs the one of '" +
                                       parentName + "': remove ': super(...)'",
                                   child, parentName, constructor->getLocation());
            }
            else if (needsArguments && !constructor->hasSuperInitializer())
            {
                found.emplace_back("The constructor of '" + child + "' needs ': super(...)' after its parameters" + reason,
                                   child, parentName, constructor->getLocation());
            }
            else if (const auto* call = constructor->getSuperInitializer();
                     call && allPrivate(parent, call->getArguments().size()))
            {
                found.emplace_back("The constructor of '" + child + "' cannot call the private constructor of '" +
                                       parentName + "'",
                                   child, parentName, call->getLocation());
            }
        }
        return found;
    }
}
