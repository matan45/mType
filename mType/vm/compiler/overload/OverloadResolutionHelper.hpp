#pragma once
#include "../../../environment/Environment.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../errors/SourceLocation.hpp"
#include "../visitors/CompilerContext.hpp"
#include "OverloadResolver.hpp"
#include <string>
#include <vector>
#include <memory>

namespace vm::compiler::overload
{
    /**
     * Resolves the calls of overloaded methods and functions during bytecode compilation
     * Uses OverloadResolver to select the best matching overload based on argument types
     * Generates mangled names for bytecode emission
     */
    class OverloadResolutionHelper
    {
    public:
        using Arguments = std::vector<std::unique_ptr<ast::ASTNode>>;

        explicit OverloadResolutionHelper(visitors::CompilerContext& context);
        ~OverloadResolutionHelper() = default;

        /**
         * Resolves instance method overload and returns the mangled name
         * @param className The class containing the method
         * @param methodName The method name (without signature)
         * @param arguments The call arguments for type inference
         * @param location Source location for error reporting
         * @param typeArguments The explicit type arguments of the call (e.g., ["Int", "String"])
         * @return Mangled method name after the class or interface that declares the method
         *         (e.g., "Calc::add/int,int", MYT-750), or the plain name when it is not known
         */
        std::string resolveInstanceMethodOverload(
            const std::string& className,
            const std::string& methodName,
            const Arguments& arguments,
            const ast::SourceLocation& location,
            const std::vector<std::string>& typeArguments = {});

        // The same for a static method; the name is that of the declaring class.
        std::string resolveStaticMethodOverload(
            const std::string& className,
            const std::string& methodName,
            const Arguments& arguments,
            const ast::SourceLocation& location,
            const std::vector<std::string>& typeArguments = {});

        // The same for a global function (e.g., "process/String,int").
        std::string resolveFunctionOverload(
            const std::string& functionName,
            const Arguments& arguments,
            const ast::SourceLocation& location,
            const std::vector<std::string>& typeArguments = {});

    private:
        visitors::CompilerContext& ctx;

        // `receiverType` is "" for a static call.
        std::shared_ptr<runtimeTypes::klass::MethodDefinition> chooseMethod(
            const std::string& qualifiedName,
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
            const std::string& receiverType,
            const std::vector<std::shared_ptr<runtimeTypes::klass::MethodDefinition>>& overloads,
            const Arguments& arguments,
            const std::vector<std::string>& typeArguments,
            const ast::SourceLocation& location) const;

        // The chosen overload; throws when several fit equally well, or when
        // none fits and the numbers of arguments and type arguments name none.
        template <typename Overload>
        static std::shared_ptr<Overload> chosen(
            const std::string& calledName,
            const OverloadResolutionResult<Overload>& result,
            const std::vector<std::shared_ptr<Overload>>& overloads,
            const std::vector<value::ParameterType>& argumentTypes,
            const std::vector<std::string>& typeArguments,
            const ast::SourceLocation& location);
    };
}
