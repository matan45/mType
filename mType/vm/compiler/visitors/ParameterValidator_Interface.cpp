#include "ParameterValidator.hpp"
#include <cstddef>
#include "../../../errors/EnvironmentException.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        // The interface declares `methodName`, but not with this many
        // parameters. Same exception and wording as a class receiver's
        // (ParameterValidator::validateParameterCount).
        [[noreturn]] void throwInterfaceArityMismatch(const std::string& methodName,
                                                      const std::vector<size_t>& declaredArities,
                                                      size_t argumentCount,
                                                      const ast::SourceLocation& location)
        {
            std::string expected;
            for (size_t i = 0; i < declaredArities.size(); ++i)
            {
                expected += (i == 0 ? "" : " or ") + std::to_string(declaredArities[i]);
            }
            throw errors::EnvironmentException(
                "Method '" + methodName + "' expects " + expected +
                " parameter(s) but got " + std::to_string(argumentCount),
                location);
        }
    }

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
            // Not an interface receiver, or no signature with this many
            // parameters. An undeclared name is reported by
            // CompileTimeValidator::validateInstanceMethodExists.
            const auto declaredArities = ctx.typeInference.interfaceMethodArities(receiverType, methodName);
            if (!declaredArities.empty())
            {
                throwInterfaceArityMismatch(methodName, declaredArities, arguments.size(), location);
            }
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
