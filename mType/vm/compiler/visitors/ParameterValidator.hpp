#pragma once
#include "CompilerContext.hpp"
#include <cstddef>
#include "../../../ast/ASTNode.hpp"
#include "../../bytecode/BytecodeProgram.hpp"
#include "../../../environment/registry/ConstructorDefinition.hpp"
#include <string>
#include <unordered_set>
#include <vector>
#include <memory>

namespace vm::compiler::visitors
{
    /**
     * Helper class for validating method and constructor parameters
     * Extracted from ClassCompiler to improve Single Responsibility Principle compliance
     * Handles: parameter count validation, type validation, generic parameter handling
     */
    class ParameterValidator
    {
    public:
        explicit ParameterValidator(CompilerContext& context);
        ~ParameterValidator() = default;

        // Main validation methods
        void validateMethodParameters(
            const std::string& methodName,
            const std::string& qualifiedName,
            const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
            const ast::SourceLocation& location);

        // MYT-611: the arguments of a call through an interface, checked
        // against the interface's signature like a class method's arguments.
        // An interface method has no metadata, so these calls were not
        // checked at all: `sink.take(5)` compiled for `take(Object o)`.
        // No-op when `receiverType` is not an interface.
        // MYT-614: the argument count is checked too. `xs.add(1, 2)` on a
        // List<Int> compiled and failed at run time; it now gets the error a
        // class receiver gets ("Method 'add' expects 1 parameter(s) but got 2").
        void validateInterfaceMethodParameters(
            const std::string& methodName,
            const std::string& receiverType,
            const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
            const std::vector<std::string>& typeArguments,
            const ast::SourceLocation& location);

        void validateConstructorParameters(
            const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
            const runtimeTypes::klass::ConstructorDefinition* constructor,
            const ast::SourceLocation& location,
            const std::unordered_map<std::string, std::string>& genericTypeBindings = {},
            const std::unordered_set<std::string>* classTypeParameters = nullptr);

    private:
        CompilerContext& ctx;

        // Helper methods
        std::string normalizeTypeString(const std::string& typeStr);

        const bytecode::BytecodeProgram::FunctionMetadata* resolveMethodMetadata(
            const std::string& qualifiedName);

        void validateParameterCount(
            const std::string& methodName,
            const bytecode::BytecodeProgram::FunctionMetadata* methodMetadata,
            size_t argumentCount,
            const ast::SourceLocation& location);

        void validateSingleParameterType(
            const std::string& methodName,
            size_t paramIndex,
            const std::string& expectedType,
            ast::ASTNode* argument,
            const ast::SourceLocation& location,
            bool isNullable = false,
            const std::unordered_set<std::string>* calleeTypeParameters = nullptr);

        struct ConstructorParameter
        {
            size_t position;  // the first one is 1
            const value::ParameterType& type;
            const std::unordered_map<std::string, std::string>& bindings;
            const std::unordered_set<std::string>* classTypeParameters;

            std::string bind(const std::string& typeName) const;
        };
        void validateConstructorArgument(const ConstructorParameter& parameter, ast::ASTNode* argument,
                                         const ast::SourceLocation& location);
        [[noreturn]] void rejectConstructorArgument(size_t position, const std::string& expected,
                                                    const std::string& actual,
                                                    const ast::SourceLocation& location) const;
        void validateConstructorArray(const ConstructorParameter& parameter, ast::ASTNode* argument,
                                      const ast::SourceLocation& location);
        void validateConstructorObject(const ConstructorParameter& parameter, ast::ASTNode* argument,
                                       value::ValueType argType, const ast::SourceLocation& location);
        void validateConstructorPrimitive(const ConstructorParameter& parameter, ast::ASTNode* argument,
                                          value::ValueType argType, const ast::SourceLocation& location);

        // validateSingleParameterType for one value: a branch of a conditional expression.
        void validateArgumentValue(
            const std::string& methodName,
            size_t paramIndex,
            const std::string& expectedType,
            ast::ASTNode* argument,
            const ast::SourceLocation& location,
            bool isNullable,
            const std::unordered_set<std::string>* calleeTypeParameters);

        [[noreturn]] void reject(const std::string& methodName, size_t paramIndex, const std::string& expected,
                                 const std::string& actual, const ast::SourceLocation& location) const;

        // The type parameters of the method and its class that the call does not bind.
        std::unordered_set<std::string> collectOpenTypeParameters(
            const bytecode::BytecodeProgram::FunctionMetadata* methodMetadata,
            const std::string& qualifiedName) const;

        bool validateGenericParameter(
            const std::string& methodName,
            const std::string& expectedType,
            value::ValueType argType,
            const std::string& argTypeStr,
            size_t paramIndex,
            const ast::SourceLocation& location,
            const std::unordered_set<std::string>* calleeTypeParameters);

        // MYT-608: `typeName` is a type parameter: declared by the callee or
        // its class and not bound by the call, or a single uppercase letter that
        // names nothing. A two-letter class (`Bx`) is a class.
        bool isTypeParameterName(const std::string& typeName,
                                 const std::unordered_set<std::string>* calleeTypeParameters) const;
    };
}
