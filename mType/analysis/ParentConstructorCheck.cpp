#include "ParentConstructorCheck.hpp"
#include "../ast/nodes/classes/ConstructorNode.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include <string>

namespace analysis
{
    std::vector<errors::InheritanceException> ParentConstructorCheck::check(
        const ast::nodes::classes::ClassNode& node, const runtimeTypes::klass::ClassDefinition& parent)
    {
        const std::string& child = node.getClassName();
        const std::string& parentName = parent.getName();
        const std::string reason = ": '" + parentName + "' has no constructor without parameters";
        const bool needsArguments = !parent.hasConstructorWithoutParameters();

        std::vector<errors::InheritanceException> found;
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
        }
        return found;
    }
}
