#include "FunctionCompiler.hpp"
#include "VoidValueCheck.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../ast/nodes/expressions/FloatNode.hpp"
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../ast/nodes/expressions/StringNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../ast/nodes/functions/ReturnNode.hpp"
#include "BoxUnboxing.hpp"
#include "ExpectedTypeScope.hpp"
#include "NumericWidening.hpp"
#include "ReturnValueCheck.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        bool unwrapAsyncPromiseReturn(const std::string& returnType, std::string& innerType)
        {
            if (returnType.find("Promise<") != 0)
            {
                return false;
            }

            size_t start = returnType.find('<') + 1;
            size_t end = returnType.rfind('>');
            if (start == std::string::npos || end == std::string::npos || end <= start)
            {
                return false;
            }

            innerType = returnType.substr(start, end - start);
            innerType.erase(0, innerType.find_first_not_of(" \t"));
            innerType.erase(innerType.find_last_not_of(" \t") + 1);
            return true;
        }

        // What a function that declares `returnType` returns: no `?`, and
        // the X of an async function's Promise<X>.
        std::string resultType(const std::string& returnType, bool isAsync)
        {
            const std::string declared = ::types::TypeConversionUtils::stripNullable(returnType);
            std::string promiseInnerType;
            return isAsync && unwrapAsyncPromiseReturn(declared, promiseInnerType) ? promiseInnerType : declared;
        }
    }

    void FunctionCompiler::validateReturnType(ast::ASTNode* node, ast::ASTNode* returnValue)
    {
        if (!ctx.functionFrameManager.isInFunction())
        {
            return;
        }

        std::string expectedReturnType = ctx.functionFrameManager.currentFrame().returnType;

        if (expectedReturnType == "auto")
        {
            return;
        }

        bool returnTypeNullable = ::types::TypeConversionUtils::isNullableType(expectedReturnType);
        expectedReturnType = ::types::TypeConversionUtils::stripNullable(expectedReturnType);
        // MYT-612: `return quiet();` (quiet returns void) has no value to return.
        if (expectedReturnType != "void")
        {
            VoidValueCheck::requireValue(ctx, returnValue);
        }
        std::string validationReturnType = expectedReturnType;
        if (ctx.functionFrameManager.currentFrame().isAsync)
        {
            std::string promiseInnerType;
            if (unwrapAsyncPromiseReturn(expectedReturnType, promiseInnerType))
            {
                // MYT-727: `return null` in a `Promise<Apple?>` function.
                returnTypeNullable = returnTypeNullable || ::types::TypeConversionUtils::isNullableType(promiseInnerType);
                validationReturnType = ::types::TypeConversionUtils::stripNullable(promiseInnerType);
            }
        }

        if (returnValue)
        {
            requireReturnsValue(node, validationReturnType);

            const ReturnValueCheck check(ctx, {expectedReturnType, validationReturnType, returnTypeNullable});
            check.require(returnValue, node->getLocation());
        }
        else
        {
            // Bare `return;`: allowed for void, async Promise<void>, and ctors (MYT-112).
            bool isAsyncVoidReturn = ctx.functionFrameManager.currentFrame().isAsync &&
                expectedReturnType == "Promise<void>";
            bool isConstructor = ctx.functionFrameManager.currentFrame().isConstructor;

            if (expectedReturnType != "void" && !isAsyncVoidReturn && !isConstructor)
            {
                throw errors::TypeException(
                    "Return type mismatch: expected " + expectedReturnType + " but got void",
                    node->getLocation()
                );
            }
        }
    }

    // MYT-613: `return <value>;` where there is nothing to return to. It
    // compiled; only using such a call's value was an error (MYT-612). MYT-744:
    // also in an async function with Promise<void> and in a lambda's block. The
    // top-level script frame (no name) is left alone.
    void FunctionCompiler::requireReturnsValue(ast::ASTNode* node, const std::string& resultType) const
    {
        const auto& frame = ctx.functionFrameManager.currentFrame();
        if (frame.isConstructor)
        {
            throw errors::TypeException("Cannot return a value from a constructor", node->getLocation());
        }
        if (resultType != "void" || ctx.functionFrameManager.getCurrentFunctionName().empty())
        {
            return;
        }
        const bool isLambda = ctx.functionFrameManager.isInLambda();
        throw errors::TypeException(
            std::string("Cannot return a value from a ") + (isLambda ? "lambda for a method" : "function") +
                " with return type '" + frame.returnType + "'. " +
                (isLambda ? "Use" : "Declare the return type, or use") + " a bare 'return;'.",
            node->getLocation());
    }

    value::Value FunctionCompiler::compileReturn(ast::ReturnNode* node)
    {
        auto* returnValue = node->getReturnValue();

        if (returnValue && ctx.functionFrameManager.isInLambda())
        {
            compileLambdaResult(node, returnValue);
        }
        else
        {
            validateReturnType(node, returnValue);
            if (returnValue)
            {
                compileReturnValue(returnValue);
            }
        }

        if (ctx.functionFrameManager.isInFunction())
        {
            // If we're already inside the finally block, return directly — don't
            // jump to finally again.
            if (ctx.exceptionManager.hasPendingFinally() && !ctx.exceptionManager.isInFinally())
            {
                emitReturnWithFinally(node, returnValue);
            }
            else if (ctx.exceptionManager.isInFinally() && ctx.exceptionManager.hasOuterFinally())
            {
                emitReturnWithOuterFinally(node, returnValue);
            }
            else if (!ctx.exceptionManager.isInFinally() && ctx.exceptionManager.hasOuterFinally())
            {
                emitReturnWithOuterFinally(node, returnValue);
            }
            else
            {
                emitReturnValueBytecode(node, returnValue);
            }
        }
        else
        {
            // Not in a function context — fallback.
            if (returnValue)
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::RETURN_VALUE, node);
            }
            else
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, node);
                ctx.emitter.emitWithLocation(bytecode::OpCode::RETURN_VALUE, node);
            }
        }

        return std::monostate{};
    }

    bool FunctionCompiler::tryEmitReturnAutoBoxing(ast::ASTNode* returnValue)
    {
        if (!ctx.functionFrameManager.isInFunction() || !returnValue)
        {
            return false;
        }

        std::string expectedReturnType = ctx.functionFrameManager.currentFrame().returnType;

        bool isBoxType = (expectedReturnType == "Int" || expectedReturnType == "Float" ||
                          expectedReturnType == "Bool" || expectedReturnType == "String");
        if (!isBoxType)
        {
            return false;
        }

        bool needsBoxing = false;
        ast::ASTNode* literalToBox = nullptr;

        if (expectedReturnType == "Int" && dynamic_cast<ast::IntegerNode*>(returnValue))
        {
            needsBoxing = true;
            literalToBox = returnValue;
        }
        else if (expectedReturnType == "Float" && dynamic_cast<ast::FloatNode*>(returnValue))
        {
            needsBoxing = true;
            literalToBox = returnValue;
        }
        else if (expectedReturnType == "Bool" && dynamic_cast<ast::BoolNode*>(returnValue))
        {
            needsBoxing = true;
            literalToBox = returnValue;
        }
        else if (expectedReturnType == "String" && dynamic_cast<ast::StringNode*>(returnValue))
        {
            needsBoxing = true;
            literalToBox = returnValue;
        }

        if (!needsBoxing)
        {
            return false;
        }

        literalToBox->accept(ctx.visitor);

        size_t classNameIndex = ctx.program.getConstantPool().addString(expectedReturnType);
        auto boxClassDef = ctx.env->findClass(expectedReturnType);
        bool boxIsValue = boxClassDef && boxClassDef->isValueClass();
        if (boxIsValue) {
            ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_VALUE_OBJECT,
                                         static_cast<uint64_t>(classNameIndex),
                                         1u, literalToBox);
            ctx.emitter.emitWithLocation(bytecode::OpCode::OBJECT_TO_VALUE, literalToBox);
        } else {
            ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_OBJECT,
                                         static_cast<uint64_t>(classNameIndex),
                                         1u, literalToBox);
        }

        return true;
    }

    bool FunctionCompiler::tryEmitReturnAutoUnboxing(ast::ASTNode* returnValue)
    {
        if (!ctx.functionFrameManager.isInFunction() || !returnValue)
        {
            return false;
        }

        const std::string effectiveType = effectiveReturnType();
        if (effectiveType.empty())
        {
            return false;
        }

        const value::ValueType expectedType = ReturnValueCheck::valueTypeOf(effectiveType);
        if (expectedType != value::ValueType::INT &&
            expectedType != value::ValueType::FLOAT &&
            expectedType != value::ValueType::BOOL &&
            expectedType != value::ValueType::STRING)
        {
            return false;
        }

        if (ctx.typeInference.inferExpressionType(returnValue) != value::ValueType::OBJECT)
        {
            return false;
        }

        std::string actualClassName = ctx.typeInference.inferExpressionClassName(returnValue);
        if (!::types::TypeConversionUtils::isBoxClassFor(expectedType, actualClassName))
        {
            return false;
        }

        // Push the wrapper, then unbox via Box.getValue(), like every other
        // store into a primitive slot (BoxUnboxing).
        returnValue->accept(ctx.visitor);
        BoxUnboxing::emitGetValue(ctx, returnValue);
        return true;
    }

    void FunctionCompiler::compileReturnValue(ast::ASTNode* returnValue)
    {
        if (tryEmitReturnAutoBoxing(returnValue) || tryEmitReturnAutoUnboxing(returnValue))
        {
            return;
        }
        const std::string returnType = effectiveReturnType();
        {
            // MYT-606: a returned literal is built as the return type.
            ExpectedTypeScope scope(ctx, ExpectedTypeScope::forOwnTarget(
                ctx, returnValue, returnType.empty() ? uncheckedReturnType() : returnType));
            returnValue->accept(ctx.visitor);
        }
        // MYT-606: `return 2;` from a float function returns a float.
        NumericWidening::widenTo(ctx, returnType, returnValue);
    }

    std::string FunctionCompiler::effectiveReturnType() const
    {
        if (!ctx.functionFrameManager.isInFunction())
        {
            return "";
        }
        const auto& frame = ctx.functionFrameManager.currentFrame();
        return frame.returnType == "auto" ? "" : resultType(frame.returnType, frame.isAsync);
    }

    std::string FunctionCompiler::uncheckedReturnType() const
    {
        if (!ctx.functionFrameManager.isInFunction())
        {
            return "";
        }
        const auto& frame = ctx.functionFrameManager.currentFrame();
        return resultType(frame.uncheckedReturnType, frame.isAsync);
    }
}
