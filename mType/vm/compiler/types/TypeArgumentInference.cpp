#include "TypeArgumentInference.hpp"
#include <cstddef>
#include <unordered_set>
#include "GenericPatternAnalyzer.hpp"
#include "../../../errors/TypeException.hpp"

namespace vm::compiler::types
{
    TypeArgumentInference::Bindings TypeArgumentInference::fromArguments(
        const bytecode::BytecodeProgram::FunctionMetadata& function, const std::vector<std::string>& argumentTypes,
        const errors::SourceLocation& location)
    {
        const auto& typeParameters = function.genericTypeParameters;
        if (function.hasNestedTypeParameters())
        {
            return GenericPatternAnalyzer().inferTypeBindings(
                function.parameterTypes, argumentTypes,
                std::unordered_set<std::string>(typeParameters.begin(), typeParameters.end()), location);
        }
        Bindings bindings;
        for (const std::string& typeParameter : typeParameters)
        {
            for (size_t i = 0; i < function.parameterTypes.size() && i < argumentTypes.size(); ++i)
            {
                if (function.parameterTypes[i] != typeParameter || argumentTypes[i].empty())
                {
                    continue;
                }
                const auto [bound, isNew] = bindings.try_emplace(typeParameter, argumentTypes[i]);
                if (!isNew && bound->second != argumentTypes[i])
                {
                    throw errors::TypeException("Type parameter '" + typeParameter + "' cannot be both '" +
                                                    bound->second + "' and '" + argumentTypes[i] + "'",
                                                location);
                }
            }
        }
        return bindings;
    }
}
