#include "ParameterValidator.hpp"
#include "../types/NullFlowPreview.hpp"
#include "ElementRead.hpp"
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
        const std::vector<std::string>& typeArguments,
        const ast::SourceLocation& location)
    {
        const auto expectedTypes = ctx.typeInference.interfaceMethodParameterTypeNames(
            receiverType, methodName, arguments.size(), typeArguments);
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
        // MYT-615: a nullable argument for a parameter that is not declared
        // `?` is rejected, as on a class receiver (the signature now records
        // the `?`; every parameter used to count as nullable).
        const std::vector<bool> takesNull =
            ctx.typeInference.interfaceMethodParametersTakeNull(receiverType, methodName, arguments.size(),
                                                                typeArguments);
        types::NullFlowPreview flow(&ctx.nullNarrowing, ctx.typeInference);
        for (size_t i = 0; i < arguments.size() && i < expectedTypes->size(); ++i)
        {
            const std::string& expectedType = (*expectedTypes)[i];
            if (expectedType.empty())
            {
                // Still names a type parameter: nothing is provable.
                ElementRead::setTakesNull(arguments[i].get(), true);
            }
            else
            {
                const bool nullable = i >= takesNull.size() || takesNull[i];
                validateSingleParameterType(methodName, i, expectedType, arguments[i].get(), location, nullable);
            }
            flow.evaluate(arguments[i].get());
        }
    }
}
