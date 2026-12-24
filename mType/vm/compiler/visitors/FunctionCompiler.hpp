#pragma once
#include "CompilerContext.hpp"
#include <cstddef>
#include "FunctionCallHelper.hpp"
#include "../analysis/LambdaCaptureStability.hpp"
#include "../../../ast/nodes/functions/FunctionNode.hpp"

#include "../../../value/ValueType.hpp"
#include <memory>

namespace vm::compiler::visitors
{
    class LambdaTarget;

    /**
     * Compiles function-related nodes to bytecode
     * Handles: functions, function calls, returns, native functions, lambdas
     */
    class FunctionCompiler
    {
    public:
        explicit FunctionCompiler(CompilerContext& context);
        ~FunctionCompiler() = default;

        // Function compilation methods
        value::Value compileFunction(ast::FunctionNode* node);
        value::Value compileFunctionCall(ast::FunctionCallNode* node);
        value::Value compileReturn(ast::ReturnNode* node);
        value::Value compileLambda(ast::LambdaNode* node);

    private:
        CompilerContext& ctx;
        std::unique_ptr<FunctionCallHelper> callHelper;

        // Helper methods for compileReturn
        // `node` is where an error is reported: the return, or a lambda's body.
        void validateReturnType(ast::ASTNode* node, ast::ASTNode* returnValue);
        // Throws where `return <value>;` has nothing to return to: `resultType`
        // is void, or the frame is a constructor's.
        void requireReturnsValue(ast::ASTNode* node, const std::string& resultType) const;
        // Throws when `returnValue` is known not to be a Promise, where the
        // frame has to return one and is not async.
        void requirePromise(ast::ASTNode* node, ast::ASTNode* returnValue, const std::string& returnType) const;
        void emitReturnWithFinally(ast::ReturnNode* node, ast::ASTNode* returnValue);
        void emitReturnWithOuterFinally(ast::ReturnNode* node, ast::ASTNode* returnValue);
        void emitReturnValueBytecode(ast::ReturnNode* node, ast::ASTNode* returnValue);

        // MYT-352: emit STACK_SCOPE_LEAVE × currentStackScopeDepth so a return
        // drains open stack-object scopes before transferring control. Required
        // for JIT inlining to be safe — when the callee frame is elided, the
        // structural LEAVE after the body never runs, so the return path itself
        // must carry the cleanup (mirrors break/continue's existing precedent
        // in ControlFlowCompiler). Safe by the escape-analysis invariant: any
        // object in the frame's stackObjects[] at return time has no live
        // references past this scope.
        void emitStackScopeLeavesBeforeReturn(ast::ASTNode* node);

        // Phase 4: Auto-boxing helper for return statements
        bool tryEmitReturnAutoBoxing(ast::ASTNode* returnValue);

        // MYT-369: complement to tryEmitReturnAutoBoxing for the reverse direction
        // (OBJECT wrapper -> primitive). validateReturnType permits returning an
        // Int/Float/Bool/String wrapper from a primitive-typed function; without
        // emitting the corresponding `getValue` call here, the caller would
        // receive an OBJECT in a primitive-tagged slot.
        bool tryEmitReturnAutoUnboxing(ast::ASTNode* returnValue);

        // The declared return type without `?`, unwrapped from Promise<...>
        // in an async function; "" outside a function or for `auto`.
        std::string effectiveReturnType() const;

        // The returned value: auto-boxed or auto-unboxed when that applies,
        // otherwise compiled for the return type (MYT-606).
        void compileReturnValue(ast::ASTNode* returnValue);

        // Helper methods for compileLambda
        // The variables in scope where a lambda is written (one per name), and
        // the ones among them its body names, which it captures (MYT-613).
        std::vector<variables::VariableTracker::LocalVariable> visibleScopeVariables() const;
        std::vector<variables::VariableTracker::LocalVariable> captureScopeVariables(
            ast::LambdaNode* node, const std::vector<variables::VariableTracker::LocalVariable>& visibleVars);
        // `target` is the method the lambda implements, null where that is not known.
        std::vector<std::string> setupLambdaFrame(ast::LambdaNode* node, const LambdaTarget* target,
                             const std::vector<variables::VariableTracker::LocalVariable>& visibleVars,
                             const std::vector<variables::VariableTracker::LocalVariable>& capturedVars,
                             const std::string& lambdaFuncName);
        void emitLambdaInstruction(size_t lambdaStart, ast::LambdaNode* node,
                                   const std::vector<variables::VariableTracker::LocalVariable>& capturedVars,
                                   size_t currentFrameStart, const std::vector<bool>& byValue,
                                   const std::string& lambdaFuncName);
        // MYT-612: capture analysis, checks and modes; body and metadata.
        analysis::CaptureStability analyzeLambdaCaptures(
            ast::LambdaNode* node, const std::vector<variables::VariableTracker::LocalVariable>& capturedVars) const;
        void checkLambdaCaptures(ast::LambdaNode* node,
                                 const std::vector<variables::VariableTracker::LocalVariable>& capturedVars,
                                 const analysis::CaptureStability& stability) const;
        std::vector<bool> lambdaCaptureModes(
            const std::vector<variables::VariableTracker::LocalVariable>& capturedVars,
            const analysis::CaptureStability& stability) const;
        void preRegisterLambda(ast::LambdaNode* node, const std::string& lambdaFuncName, size_t lambdaStart);
        // The result of a lambda, checked and converted like any return value.
        void compileLambdaResult(ast::ASTNode* node, ast::ASTNode* result);
        void requireLambdaResult(const ast::LambdaNode* node, const LambdaTarget& target) const;
        void compileLambdaBody(ast::LambdaNode* node, const LambdaTarget* target,
                               analysis::CaptureStability stability);
        std::vector<std::string> lambdaLocalNames(size_t& localCount) const;
        void registerLambdaMetadata(ast::LambdaNode* node, const std::string& lambdaFuncName,
                                    size_t lambdaStart, size_t lambdaEnd, std::vector<std::string> parameterTypes,
                                    std::vector<std::string> localVarNames, size_t localCount);

        // MYT-280: returns true iff `name` is a generic type parameter currently
        // in scope (free function, method, or enclosing class) AND that parameter
        // MAY be instantiated with a nullable type — i.e. it has no constraint
        // or any of its constraints is nullable. Returns false when the name is
        // not a generic parameter in scope (caller falls through to normal
        // validation) or when every constraint is non-nullable.
        bool isGenericParamWithPossiblyNullableInstantiation(const std::string& name) const;
    };
}
