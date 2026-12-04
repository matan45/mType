#include "ParameterValidator.hpp"
#include <cstddef>

namespace vm::compiler::visitors
{
    void ParameterValidator::validateInterfaceMethodParameters(
        const std::string& methodName,
        const std::string& receiverType,
        const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
        const ast::SourceLocation& location)
    {
        const auto expectedTypes =
            ctx.typeInference.interfaceMethodParameterTypeNames(receiverType, methodName, arguments.size());
        if (!expectedTypes)
        {
            return;
        }
        for (size_t i = 0; i < arguments.size() && i < expectedTypes->size(); ++i)
        {
            const std::string& expectedType = (*expectedTypes)[i];
            if (expectedType.empty())
            {
                continue; // still names a type parameter: nothing is provable
            }
            // An interface signature does not record a parameter's `?`, so the
            // parameter counts as nullable: no null-safety rejection is added.
            validateSingleParameterType(methodName, i, expectedType, arguments[i].get(), location, true);
        }
    }
}
