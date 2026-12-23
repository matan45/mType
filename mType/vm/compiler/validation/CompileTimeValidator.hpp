#pragma once
#include "../../../ast/ASTNode.hpp"
#include <cstddef>
#include "../../../environment/Environment.hpp"
#include "../../bytecode/BytecodeProgram.hpp"
#include <string>
#include <memory>
#include <vector>

namespace vm::compiler::validation
{
    /**
     * Compile-time validation helper
     * Validates that functions, methods, variables, and classes exist at compile time
     * Prevents runtime "not found" errors by catching them during compilation
     */
    class CompileTimeValidator
    {
    public:
        explicit CompileTimeValidator(
            std::shared_ptr<environment::Environment> env,
            bytecode::BytecodeProgram& prog
        );
        ~CompileTimeValidator() = default;

        // Function validation
        void validateFunctionExists(const std::string& functionName, const ast::SourceLocation& location,
                                   const std::string& currentClassName = "");
        void validateStaticMethodExists(const std::string& className, const std::string& methodName,
                                       size_t argCount, const ast::SourceLocation& location);

        // Method validation
        void validateInstanceMethodExists(const std::string& className, const std::string& methodName,
                                         size_t argCount, const ast::SourceLocation& location);
        void validateConstructorExists(const std::string& className, size_t argCount,
                                      const ast::SourceLocation& location);

        // Variable validation
        void validateVariableExists(const std::string& varName, const ast::SourceLocation& location);

        // Class validation
        void validateClassExists(const std::string& className, const ast::SourceLocation& location);
        void validateParentClassExists(const std::string& parentClassName, const ast::SourceLocation& location);

        // Generic type validation
        void validateTypeIsNotRawGeneric(const std::string& typeName, const ast::SourceLocation& location);

        // Method implementation validation (called after class registration)
        void validateAllMethodsHaveBytecode(const std::string& className, const ast::SourceLocation& location);

    private:
        std::shared_ptr<environment::Environment> environment;
        bytecode::BytecodeProgram& program;

        // A single capital letter that names no class or interface: a type
        // parameter outside its declaration, which nothing can be checked on.
        bool isUndeclaredTypeParameter(const std::string& name) const;

        // Helper to get fully qualified method name
        std::string getQualifiedMethodName(const std::string& className, const std::string& methodName,
                                          size_t argCount, bool isStatic = false);

        // Helper to check if a method exists in an interface or any of its parent interfaces
        bool hasMethodInInterfaceHierarchy(
            std::shared_ptr<runtimeTypes::klass::InterfaceDefinition> interfaceDef,
            const std::string& methodName);
    };
}
