#include "ConstructorAccess.hpp"
#include "SupertypeProjector.hpp"
#include "../../../ast/AccessRule.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ConstructorDefinition.hpp"
#include "../../../errors/AccessViolationException.hpp"

namespace vm::compiler::types
{
    void ConstructorAccess::require(const environment::Environment& environment, const std::string& className,
                                    const runtimeTypes::klass::ConstructorDefinition& constructor,
                                    const std::string& caller, const errors::SourceLocation& location)
    {
        const ast::AccessModifier access = constructor.getAccessModifier();
        if (access == ast::AccessModifier::PUBLIC || caller == className)
        {
            return;
        }
        // By the names of the parents: the language server does not link the
        // definitions of classes to each other.
        const bool isSubclass = !caller.empty() && SupertypeProjector(environment).farthest(caller, className);
        if (!ast::isAccessAllowed(access, false, isSubclass))
        {
            throw errors::AccessViolationException::ofConstructor(className, access, caller, location);
        }
    }
}
