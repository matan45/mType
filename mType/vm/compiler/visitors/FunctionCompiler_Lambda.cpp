#include "FunctionCompiler.hpp"
#include "BoxUnboxing.hpp"
#include "ExitIsolation.hpp"
#include "ExpectedTypeScope.hpp"
#include "LambdaTarget.hpp"
#include "LambdaTargetCheck.hpp"
#include "VoidValueCheck.hpp"
#include "../types/NullConditionFacts.hpp"
#include "../validation/ReturnPathValidator.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../analysis/LambdaCaptureStability.hpp"
#include "../analysis/NestedReferenceCollector.hpp"
#include "../../../constants/SecurityConstants.hpp"
#include <algorithm>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace vm::compiler::visitors
{
    std::vector<variables::VariableTracker::LocalVariable> FunctionCompiler::visibleScopeVariables() const
    {
        std::vector<variables::VariableTracker::LocalVariable> visibleVars;
        const auto& currentLocals = ctx.variableTracker.getLocals();

        // All variables of the current function frame.
        size_t currentFrameStart = ctx.functionFrameManager.isInFunction()
                                       ? ctx.functionFrameManager.currentFrame().localStartSlot
                                       : 0;

        // MYT-612: one variable per name, the one the name resolves to
        // (the last declared, as VariableTracker::findVisibleLocal finds it).
        // A lambda's frame numbers its slots from 0, so the locals of the
        // frames around it were captured again at every nesting level: a
        // lambda nested ten deep captured 511 variables.
        std::unordered_map<std::string, size_t> lastDeclared;
        for (size_t i = 0; i < currentLocals.size(); ++i)
        {
            if (currentLocals[i].slot >= currentFrameStart)
            {
                lastDeclared[currentLocals[i].name] = i;
            }
        }
        for (size_t i = 0; i < currentLocals.size(); ++i)
        {
            const auto& local = currentLocals[i];
            if (local.slot >= currentFrameStart && lastDeclared[local.name] == i)
            {
                visibleVars.push_back(local);
            }
        }

        return visibleVars;
    }

    // MYT-613: a lambda captures the variables its body names, not every
    // variable in scope. A lambda in a large function carried every local:
    // one LAMBDA operand, one shared-frame registration at creation and one
    // stack slot per call for each. The names come from the whole body, the
    // bodies of lambdas nested in it included (they capture through this
    // lambda's frame); the collector does not track scope, so a name the body
    // declares itself still counts, which the shadowing checks rely on. When
    // the collector gives up on an unknown node, everything is captured.
    // `this` is always captured: a bare field name or method call in the body
    // goes through it without naming it.
    std::vector<variables::VariableTracker::LocalVariable> FunctionCompiler::captureScopeVariables(
        ast::LambdaNode* node, const std::vector<variables::VariableTracker::LocalVariable>& visibleVars)
    {
        const auto refs = analysis::NestedReferenceCollector::collect(node);
        std::vector<variables::VariableTracker::LocalVariable> capturedVars;
        for (const auto& local : visibleVars)
        {
            if (refs.pessimistic || local.name == "this" || refs.names.count(local.name) > 0)
            {
                // Mark captured to prevent slot reuse.
                ctx.variableTracker.markVariableAsCaptured(local.slot);
                capturedVars.push_back(local);
            }
        }
        return capturedVars;
    }

    std::vector<std::string> FunctionCompiler::setupLambdaFrame(ast::LambdaNode* node, const LambdaTarget* target,
                                            const std::vector<variables::VariableTracker::LocalVariable>& visibleVars,
                                            const std::vector<variables::VariableTracker::LocalVariable>& capturedVars,
                                            const std::string& lambdaFuncName)
    {
        const auto& params = node->getParameters();
        std::vector<std::string> parameterTypeNames;

        // C# semantics: lambda parameters cannot shadow outer-scope variables
        // (any in scope, captured or not).
        for (const auto& param : params)
        {
            for (const auto& captured : visibleVars)
            {
                if (param.name == captured.name)
                {
                    throw errors::TypeException(
                        "Lambda parameter '" + param.name + "' shadows outer scope variable. "
                        "Variable shadowing is not allowed in lambdas (C# semantics).",
                        node->getLocation());
                }
            }
        }

        ctx.functionFrameManager.enterFunctionFrame(lambdaFuncName,
                                                    target ? target->returnType(ctx, *node) : "auto",
                                                    0,
                                                    ctx.variableTracker.getCurrentScopeDepth(),
                                                    true,
                                                    node->getIsAsync());

        // Store captured names in the frame for shadowing validation.
        auto& currentFrame = ctx.functionFrameManager.currentFrame();
        currentFrame.uncheckedReturnType = target && currentFrame.returnType == "auto" ? target->uncheckedReturnType() : "";
        for (const auto& captured : capturedVars)
        {
            currentFrame.capturedVariableNames.push_back(captured.name);
        }

        ctx.variableTracker.beginScope();

        // Resolve lambda parameter types from the expected-type context.
        std::vector<std::pair<value::ValueType, std::string>> resolvedParamTypes;

        if (target)
        {
            for (const auto& [parameterName, parameterType] : target->method().parameters)
            {
                const std::string paramTypeName = target->resolve(parameterType);

                value::ValueType paramType;
                std::string paramClassName = "";

                if (paramTypeName == "int") paramType = value::ValueType::INT;
                else if (paramTypeName == "float") paramType = value::ValueType::FLOAT;
                else if (paramTypeName == "bool") paramType = value::ValueType::BOOL;
                else if (paramTypeName == "string") paramType = value::ValueType::STRING;
                else if (paramTypeName == "void" || LambdaTarget::isOpen(paramTypeName)) paramType = value::ValueType::VOID;
                else
                {
                    paramType = value::ValueType::OBJECT;
                    paramClassName = paramTypeName;
                }

                resolvedParamTypes.push_back({paramType, paramClassName});
            }
        }

        // Lambda parameters occupy slots 0, 1, 2, …
        for (size_t i = 0; i < params.size(); ++i)
        {
            if (i < resolvedParamTypes.size())
            {
                ctx.variableTracker.declareLocal(params[i].name, resolvedParamTypes[i].first, resolvedParamTypes[i].second);

                if (!resolvedParamTypes[i].second.empty()) {
                    parameterTypeNames.push_back(resolvedParamTypes[i].second);
                } else {
                    std::string typeName;
                    switch (resolvedParamTypes[i].first) {
                        case value::ValueType::INT: typeName = "int"; break;
                        case value::ValueType::FLOAT: typeName = "float"; break;
                        case value::ValueType::BOOL: typeName = "bool"; break;
                        case value::ValueType::STRING: typeName = "string"; break;
                        case value::ValueType::VOID: typeName = "void"; break;
                        default: typeName = "object"; break;
                    }
                    parameterTypeNames.push_back(typeName);
                }
            }
            else
            {
                ctx.variableTracker.declareLocal(params[i].name, value::ValueType::VOID, "");
                parameterTypeNames.push_back("auto");
            }
        }

        // Captured variables occupy slots after parameters.
        for (const auto& capture : capturedVars)
        {
            ctx.variableTracker.declareCapture(capture);
        }

        ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());

        return parameterTypeNames;
    }

    void FunctionCompiler::emitLambdaInstruction(size_t lambdaStart, ast::LambdaNode* node,
                                                 const std::vector<variables::VariableTracker::LocalVariable>&
                                                 capturedVars,
                                                 size_t currentFrameStart,
                                                 const std::vector<bool>& byValue,
                                                 const std::string& lambdaFuncName)
    {
        const auto& params = node->getParameters();

        // Operands layout: [lambdaStart, paramCount, captureCount, interface, functionNameIdx,
        //                   captureSlot1..N, paramNameIdx1..N, capturedNameIdx1..N,
        //                   captureModeWord1..M]
        // MYT-744: `interface` is a position in the program's
        // LambdaInterfaceTable. MYT-612: after the names comes one
        // capture-mode bit per capture (set: by value), 64 per word.
        std::vector<uint64_t> operands;
        operands.push_back(static_cast<uint64_t>(lambdaStart));
        operands.push_back(static_cast<uint64_t>(params.size()));
        operands.push_back(static_cast<uint64_t>(capturedVars.size()));
        operands.push_back(ctx.program.lambdaInterfaces().add(LambdaTarget::runtimeType(ctx)));

        size_t funcNameIdx = ctx.program.getConstantPool().addString(lambdaFuncName);
        operands.push_back(static_cast<uint64_t>(funcNameIdx));

        for (const auto& capture : capturedVars)
        {
            operands.push_back(static_cast<uint64_t>(capture.slot - currentFrameStart));
        }
        for (const auto& param : params)
        {
            operands.push_back(static_cast<uint64_t>(ctx.program.getConstantPool().addString(param.name)));
        }
        for (const auto& capture : capturedVars)
        {
            operands.push_back(static_cast<uint64_t>(ctx.program.getConstantPool().addString(capture.name)));
        }
        for (size_t word = 0; word * 64 < byValue.size(); ++word)
        {
            uint64_t bits = 0;
            for (size_t bit = 0; bit < 64 && word * 64 + bit < byValue.size(); ++bit)
            {
                bits |= byValue[word * 64 + bit] ? (uint64_t{1} << bit) : 0;
            }
            operands.push_back(bits);
        }

        if (operands.size() > constants::security::MAX_OPERANDS_PER_INSTR)
        {
            throw errors::TypeException(
                "A lambda here captures too many variables (" + std::to_string(capturedVars.size()) +
                "): move it into a smaller function", node->getLocation());
        }
        ctx.emitter.emitWithLocation(bytecode::OpCode::LAMBDA, operands, node);
    }

    value::Value FunctionCompiler::compileLambda(ast::LambdaNode* node)
    {
        LambdaTargetCheck::require(ctx, *node);

        // MYT-629: numbered per program, not per process.
        std::string lambdaFuncName = ctx.program.nextLambdaName();

        ctx.emitter.emitWithLocation(bytecode::OpCode::JUMP, 0u, node);
        size_t skipJump = ctx.program.getCurrentOffset() - 1;
        size_t lambdaStart = ctx.program.getCurrentOffset();
        size_t savedNextLocalSlot = ctx.variableTracker.getNextLocalSlot();

        const auto visibleVars = visibleScopeVariables();
        auto capturedVars = captureScopeVariables(node, visibleVars);
        size_t currentFrameStart = ctx.functionFrameManager.isInFunction()
                                       ? ctx.functionFrameManager.currentFrame().localStartSlot
                                       : 0;
        auto stability = analyzeLambdaCaptures(node, capturedVars);
        checkLambdaCaptures(node, capturedVars, stability);
        const std::vector<bool> byValue = lambdaCaptureModes(capturedVars, stability);

        ctx.variableTracker.resetLocalSlot();
        preRegisterLambda(node, lambdaFuncName, lambdaStart);
        const auto known = LambdaTarget::of(ctx, *node);
        const LambdaTarget* target = known ? &*known : nullptr;
        std::vector<std::string> parameterTypes = setupLambdaFrame(node, target, visibleVars, capturedVars,
                                                                   lambdaFuncName);

        size_t localCount = 0;
        std::vector<std::string> localVarNames;
        {
            ExitIsolation isolation(ctx);
            compileLambdaBody(node, target, std::move(stability));
            localVarNames = lambdaLocalNames(localCount);
        }
        ctx.variableTracker.endScope();
        ctx.functionFrameManager.exitFunctionFrame();

        size_t lambdaEnd = ctx.program.getCurrentOffset();
        ctx.program.patchJump(skipJump, static_cast<uint64_t>(lambdaEnd));
        registerLambdaMetadata(node, lambdaFuncName, lambdaStart, lambdaEnd, std::move(parameterTypes),
                               std::move(localVarNames), localCount);

        emitLambdaInstruction(lambdaStart, node, capturedVars, currentFrameStart, byValue, lambdaFuncName);
        ctx.variableTracker.setLocalSlot(savedNextLocalSlot);
        return std::monostate{};
    }

    // Registered before the body compiles, so exception tables can be added
    // during body compilation.
    void FunctionCompiler::preRegisterLambda(ast::LambdaNode* node, const std::string& lambdaFuncName,
                                             size_t lambdaStart)
    {
        bytecode::BytecodeProgram::FunctionMetadata tempMetadata;
        tempMetadata.name = lambdaFuncName;
        tempMetadata.startOffset = lambdaStart;
        tempMetadata.instructionCount = 0;
        tempMetadata.localCount = 0;
        tempMetadata.parameterCount = node->getParameters().size();
        tempMetadata.returnType = "auto";
        tempMetadata.isAsync = node->getIsAsync();
        tempMetadata.isStatic = false;
        tempMetadata.isNative = false;
        ctx.program.registerFunction(lambdaFuncName, tempMetadata);
    }

    // Lambda body compiles in the enclosing class context — ctx.currentClassNode
    // is already set from the enclosing class/method compilation.
    void FunctionCompiler::compileLambdaBody(ast::LambdaNode* node, const LambdaTarget* target,
                                             analysis::CaptureStability stability)
    {
        auto* body = node->getBody();
        // What the lambda is expected to be is not what its body is.
        const ExpectedTypeScope bodyScope(ctx, types::ExpectedTypeContext::unknown());
        // MYT-608: a lambda may run after a field changed, so only variable
        // facts from outside hold in its body.
        types::NullNarrowingBarrier outerFieldFacts(ctx.nullNarrowing, types::NullNarrowingTracker::Barrier::Paths);
        // MYT-611: nor does a fact about a variable that can be assigned
        // before the lambda runs (`if (b != null) { r = () -> b.value; }
        // b = null;` used to compile and fail at run time).
        ctx.nullNarrowing.hideOuterFacts(stability.unstableNames, stability.allUnstable);

        if (node->isExpressionLambda() && effectiveReturnType() == "void")
        {
            // Its value, if it has one, is dropped. A void call is the
            // statement of the body; `i++` still leaves a value here.
            const VoidValueCheck::StatementCall statement(ctx, body);
            body->accept(ctx.visitor);
        }
        else if (node->isExpressionLambda())
        {
            // MYT-748: whether the target method returns void may not be known.
            std::optional<VoidValueCheck::StatementCall> statement;
            if (effectiveReturnType().empty())
            {
                statement.emplace(ctx, body);
            }
            compileLambdaResult(body, body);
        }
        else
        {
            if (target)
            {
                requireLambdaResult(node, *target);
            }
            // New scope for the body so it can shadow captured variables.
            ctx.variableTracker.beginScope();
            body->accept(ctx.visitor);
            ctx.variableTracker.endScope();
            // Implicit return null if no explicit return.
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, node);
        }
        if (node->getIsAsync())
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::CREATE_PROMISE, node);
        }
        ctx.emitter.emitWithLocation(bytecode::OpCode::RETURN_VALUE, node);
    }

    // MYT-735: a block that can end without a `return` gives null.
    void FunctionCompiler::requireLambdaResult(const ast::LambdaNode* node, const LambdaTarget& target) const
    {
        const std::string returnType = effectiveReturnType();
        if (!returnType.empty() && returnType != "void" &&
            !::types::TypeConversionUtils::isNullableType(ctx.functionFrameManager.currentFrame().returnType) &&
            !::types::TypeConversionUtils::isNullableType(returnType))
        {
            validation::ReturnPathValidator::validateMethodReturns(
                node->getBody(), value::ValueType::OBJECT, returnType, target.method().name, node->getLocation(),
                "Lambda for");
        }
    }

    void FunctionCompiler::compileLambdaResult(ast::ASTNode* node, ast::ASTNode* result)
    {
        const ExpectedTypeScope scope(ctx, LambdaTarget::resultContext(effectiveReturnType(), result));
        validateReturnType(node, result);
        compileReturnValue(result);
        if (effectiveReturnType().empty() && isComputed(result))
        {
            const std::string box = ctx.typeInference.inferExpressionClassName(result);
            if (::types::TypeConversionUtils::isBoxClass(box) && BoxUnboxing::isLoaded(ctx, box))
            {
                BoxUnboxing::emitGetValue(ctx, result);
            }
        }
    }

    // The caller does not know what `x -> x + 1` gives when the `R` is open, and
    // reads `numbers[service.convert(1, x -> x + 1)]` as it reads an int.
    bool FunctionCompiler::isComputed(ast::ASTNode* result) const
    {
        using namespace ast::nodes::expressions;
        if (const auto* variable = dynamic_cast<const VariableNode*>(result))
        {
            // Of the body: a parameter or a captured one is passed on as it is.
            const auto* local = ctx.variableTracker.findLocalByName(variable->getName());
            return local && !local->isCaptured &&
                local->scopeDepth > ctx.functionFrameManager.currentFrame().scopeDepthStart + 1 &&
                !ctx.typeInference.inferExpressionNullable(result);
        }
        return dynamic_cast<const BinaryExpNode*>(result) || dynamic_cast<const UnaryExpNode*>(result) ||
            dynamic_cast<const TernaryExpNode*>(result);
    }

    // Local variable names for debugging, collected before the frame exits.
    std::vector<std::string> FunctionCompiler::lambdaLocalNames(size_t& localCount) const
    {
        const auto& locals = ctx.variableTracker.getLocals();
        const auto& currentFrame = ctx.functionFrameManager.currentFrame();
        localCount = ctx.functionFrameManager.getLocalCount();
        std::vector<std::string> localVarNames(localCount);
        for (const auto& local : locals)
        {
            if (local.slot >= currentFrame.localStartSlot)
            {
                size_t relativeSlot = local.slot - currentFrame.localStartSlot;
                if (relativeSlot < localCount)
                {
                    localVarNames[relativeSlot] = local.name;
                }
            }
        }
        return localVarNames;
    }

    void FunctionCompiler::registerLambdaMetadata(ast::LambdaNode* node, const std::string& lambdaFuncName,
                                                  size_t lambdaStart, size_t lambdaEnd,
                                                  std::vector<std::string> parameterTypes,
                                                  std::vector<std::string> localVarNames, size_t localCount)
    {
        // Preserve exception table built during body compilation.
        const auto* existingMetadata = ctx.program.getFunction(lambdaFuncName);

        bytecode::BytecodeProgram::FunctionMetadata metadata;
        metadata.name = lambdaFuncName;
        metadata.startOffset = lambdaStart;
        metadata.instructionCount = lambdaEnd - lambdaStart;
        metadata.localCount = localCount;
        metadata.parameterCount = node->getParameters().size();
        metadata.parameterTypes = std::move(parameterTypes);
        metadata.returnType = "auto";
        metadata.isNative = false;
        metadata.isAsync = node->getIsAsync();
        metadata.localVariableNames = std::move(localVarNames);

        if (existingMetadata)
        {
            metadata.exceptionTable = existingMetadata->exceptionTable;
        }

        ctx.program.registerFunction(lambdaFuncName, metadata);
    }
}
