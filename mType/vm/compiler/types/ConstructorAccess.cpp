#include "ConstructorAccess.hpp"
#include "../overload/AccessibleOverloads.hpp"
#include "../../../errors/AccessViolationException.hpp"

namespace vm::compiler::types
{
    void ConstructorAccess::require(const environment::Environment& environment, const std::string& className,
                                    const runtimeTypes::klass::ConstructorDefinition& constructor,
                                    const std::string& caller, const errors::SourceLocation& location)
    {
        const ast::AccessModifier access = constructor.getAccessModifier();
        if (!overload::AccessibleOverloads(environment, caller).allows(access, className))
        {
            throw errors::AccessViolationException::ofConstructor(className, access, caller, location);
        }
    }
}
