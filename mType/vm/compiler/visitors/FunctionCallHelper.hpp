#pragma once
#include "CompilerContext.hpp"
#include "../overload/OverloadResolutionHelper.hpp"
#include "../types/TypeArgumentInference.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../value/ValueType.hpp"
#include <vector>
#include <string>
#include <memory>
#include <optional>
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

        // MYT-228: when set, emitBindTypeArgsIfNeeded will emit a BIND_TYPE_ARGS
        // opcode just before the terminal CALL_* emit. compileFunctionCall
        // save/restores this around the emit dispatch so nested generic calls
        // (e.g. arguments that are themselves generic calls) don't clobber
        // the outer call's bindings. Stores a copy of the map (not a pointer)
        // because nested compileFunctionCall calls may reallocate
        // ctx.genericTypeBindingStack while our emit is still pending.
        std::optional<std::unordered_map<std::string, std::string>> pendingBindings_;

        // Helper methods
        bool setupGenericTypeBindings(ast::FunctionCallNode* node, const std::string& functionName);

        // MYT-630 (item 2): `hashCode(this)` written in the instance method
        // hashCode() (no parameters) of the class being compiled, when the
        // call means the native (no script function named hashCode).
        bool isHashCodeOfThisInOwnHashCode(const std::string& functionName,
                                           const std::vector<std::unique_ptr<ast::ASTNode>>& arguments) const;

        // The types of the function's type parameters in this call.
        types::TypeArgumentInference::Bindings explicitTypeArguments(
            const ast::FunctionCallNode& node, const bytecode::BytecodeProgram::FunctionMetadata& function) const;
        types::TypeArgumentInference::Bindings inferredTypeArguments(
            const ast::FunctionCallNode& node, const bytecode::BytecodeProgram::FunctionMetadata& function);

        void inferFromReturnType(
            const bytecode::BytecodeProgram::FunctionMetadata* funcMetadata,
            std::unordered_map<std::string, std::string>& typeBindings,
            const ast::SourceLocation& location
        );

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
        // against: the resolved overload's metadata, else the declaration.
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

        // Phase 4: Auto-boxing helper
        void compileArgumentWithAutoBoxing(ast::ASTNode* argument,
                                          const std::string& expectedTypeName,
                                          value::ValueType expectedType);

        // MYT-228: emit BIND_TYPE_ARGS for the current call if pendingBindings_
        // is set and non-empty. Call this immediately before each terminal
        // CALL_* emit, AFTER arguments have been pushed onto the operand
        // stack (so that nested generic calls in arguments can't clobber the
        // pendingTypeArgs scratch slot before our CALL consumes it).
        // Forward-from-caller detection delegates to isTypeParamInScope
        // (GenericScopeHelper.hpp) — shared with ClassCompiler and
        // ExpressionCompiler.
        void emitBindTypeArgsIfNeeded(ast::ASTNode* node);
    };
}
