#pragma once
#include "CompilerContext.hpp"
#include "../overload/OverloadResolutionHelper.hpp"
#include "../types/TypeArgumentInference.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../value/ValueType.hpp"
#include <vector>
#include <string>
#include <memory>
#include <unordered_map>

namespace vm::compiler::visitors
{
    /**
     * Helper class for compiling function calls
     * Extracted from FunctionCompiler to improve Single Responsibility Principle compliance
     * Handles: function call compilation, parameter validation, generic type binding, method calls
     */
    class FunctionCallHelper
    {
    public:
        explicit FunctionCallHelper(CompilerContext& context);
        ~FunctionCallHelper() = default;

        // Main compilation method
        value::Value compileFunctionCall(ast::FunctionCallNode* node);

    private:
        CompilerContext& ctx;
        std::unique_ptr<overload::OverloadResolutionHelper> overloadResolver;

        // MYT-228: the type arguments emitBindTypeArgsIfNeeded emits just before
        // the terminal CALL_*. compileFunctionCall saves and restores them
        // around the emit dispatch, so that a generic call among the arguments
        // does not clobber the outer call's.
        std::unordered_map<std::string, std::string> pendingBindings_;

        // Helper methods
        // The type arguments of the call, written or inferred, by the names of
        // the type parameters they stand for; empty for a function without any.
        types::TypeArgumentInference::Bindings typeArgumentsOf(const ast::FunctionCallNode& node,
                                                               const std::string& functionName) const;
        // The result type of a call of a generic function, with its bindings pushed.
        void cacheReturnType(ast::FunctionCallNode* node, const std::string& resolvedFunctionName);

        // MYT-630 (item 2): `hashCode(this)` written in the instance method
        // hashCode() (no parameters) of the class being compiled, when the
        // call means the native (no script function named hashCode).
        bool isHashCodeOfThisInOwnHashCode(const std::string& functionName,
                                           const std::vector<std::unique_ptr<ast::ASTNode>>& arguments) const;

        // The types of the function's type parameters in this call.
        types::TypeArgumentInference::Bindings explicitTypeArguments(
            const ast::FunctionCallNode& node, const bytecode::BytecodeProgram::FunctionMetadata& function) const;
        types::TypeArgumentInference::Bindings inferredTypeArguments(
            const ast::FunctionCallNode& node, const bytecode::BytecodeProgram::FunctionMetadata& function) const;

        // MYT-602: the metadata name of the static method a `Cls::m(args)`
        // call resolves to (mangled, `$static`). Returns `functionName` when
        // the class is unknown.
        std::string resolveStaticCallMetadataName(ast::FunctionCallNode* node,
                                                  const std::string& functionName);

        // MYT-602: `resolvedFunctionName` is the overload picked by
        // compileFunctionCall (a mangled name when the function is
        // overloaded); its metadata is checked. Messages use `functionName`.
        void validateFunctionParameters(ast::FunctionCallNode* node, const std::string& functionName,
                                        const std::string& resolvedFunctionName,
                                        const std::vector<std::unique_ptr<ast::ASTNode>>& arguments);

        // MYT-610: the parameter types a static call's arguments are compiled
        // against, as declared: the resolved overload's metadata, else the class.
        std::vector<std::string> staticCallParameterTypes(const std::string& className,
                                                          const std::string& methodName,
                                                          const std::string& resolvedMethodName,
                                                          size_t argCount) const;
        void emitStaticMethodCall(ast::FunctionCallNode* node, const std::string& functionName,
                                 const std::vector<std::unique_ptr<ast::ASTNode>>& arguments);

        void emitOwnInstanceMethodCall(ast::FunctionCallNode* node, const std::string& functionName,
                                         const std::vector<std::unique_ptr<ast::ASTNode>>& arguments);

        void emitRegularFunctionCall(ast::FunctionCallNode* node, const std::string& functionName,
                                    const std::vector<std::unique_ptr<ast::ASTNode>>& arguments);

        // MYT-228: emit BIND_TYPE_ARGS for the current call unless
        // pendingBindings_ is empty. Call this immediately before each terminal
        // CALL_* emit, AFTER arguments have been pushed onto the operand
        // stack (so that nested generic calls in arguments can't clobber the
        // pendingTypeArgs scratch slot before our CALL consumes it).
        // Forward-from-caller detection delegates to isTypeParamInScope
        // (GenericScopeHelper.hpp) — shared with ClassCompiler and
        // ExpressionCompiler.
        void emitBindTypeArgsIfNeeded(ast::ASTNode* node);
    };
}
