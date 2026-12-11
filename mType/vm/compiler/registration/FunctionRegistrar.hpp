#pragma once
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/nodes/functions/FunctionNode.hpp"
#include "../../../environment/Environment.hpp"
#include "../../bytecode/BytecodeProgram.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include <memory>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace vm::compiler::registration
{
    // PHASE 2 / MYT-602: for each parameter, the declared type parameters its
    // type mentions inside type arguments (`T[]`, `Box<T>`; a bare `T` counts
    // nothing). Filled into FunctionMetadata::parameterTypeParameterUsage, it
    // turns on nested inference (T from a T[] argument). Shared by free
    // functions and generic static methods.
    std::vector<std::unordered_set<std::string>> computeParameterTypeParameterUsage(
        const std::vector<std::pair<std::string, std::shared_ptr<ast::GenericType>>>& parameters,
        const std::vector<ast::GenericTypeParameter>& typeParameters);

    /**
     * Pre-registers function signatures before compilation
     * This allows forward references and mutual recursion
     */
    class FunctionRegistrar
    {
    public:
        explicit FunctionRegistrar(
            std::shared_ptr<environment::Environment> environment,
            bytecode::BytecodeProgram& program);
        ~FunctionRegistrar() = default;

        // Main registration method
        void registerFunctionSignatures(ast::ASTNode* node);

        // Validate @Throw annotations after classes are registered
        void validateThrowAnnotations(ast::ASTNode* node);

    private:
        std::shared_ptr<environment::Environment> environment;
        bytecode::BytecodeProgram& program;

        // Helper methods
        void registerSingleFunction(ast::FunctionNode* functionNode);
        void validateSingleFunctionThrow(ast::FunctionNode* functionNode);
    };
}
