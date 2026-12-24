#include "FunctionCompiler.hpp"
#include "VoidValueCheck.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../ast/nodes/expressions/FloatNode.hpp"
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../ast/nodes/expressions/StringNode.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../ast/nodes/functions/ReturnNode.hpp"
#include "ArrayLiteralRetype.hpp"
#include "../types/NullableSpelling.hpp"
#include "BoxUnboxing.hpp"
#include "ExpectedTypeScope.hpp"
#include "NumericWidening.hpp"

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

        value::ValueType declaredTypeToValueType(const std::string& typeName)
        {
            if (typeName == "int") return value::ValueType::INT;
            if (typeName == "float") return value::ValueType::FLOAT;
            if (typeName == "string") return value::ValueType::STRING;
            if (typeName == "bool") return value::ValueType::BOOL;
            if (typeName == "void") return value::ValueType::VOID;
            if (typeName.find("Array<") == 0 || ::types::TypeConversionUtils::hasArraySuffix(typeName)) {
                return value::ValueType::ARRAY;
            }
            return value::ValueType::OBJECT;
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

            // MYT-280: only skip the null-safety check when the return type is a
            // generic parameter that COULD be instantiated nullable (unbound, or
            // any constraint nullable). A T bound by a non-nullable type cannot
            // be null at any legal instantiation. The cheap syntactic gate stays
            // as a fast-path (skips the helper for any type name that isn't a
            // single uppercase letter).
            bool skipForGeneric =
                ::types::TypeConversionUtils::isGenericTypeParameter(expectedReturnType)
                && isGenericParamWithPossiblyNullableInstantiation(expectedReturnType);
            if (!returnTypeNullable && !skipForGeneric &&
                ctx.typeInference.inferExpressionNullable(returnValue))
            {
                throw errors::TypeException(
                    "Cannot return nullable value from function with non-nullable return type '" +
                    expectedReturnType + "'. Use " + types::NullableSpelling::of(expectedReturnType) +
                    " to allow null returns.",
                    node->getLocation()
                );
            }

            requirePromise(node, returnValue, expectedReturnType);
            value::ValueType actualType = ctx.typeInference.inferExpressionType(returnValue);

            value::ValueType expectedType = declaredTypeToValueType(validationReturnType);

            if (actualType != value::ValueType::VOID && expectedType != value::ValueType::VOID)
            {
                if (actualType != expectedType)
                {
                    if (!(expectedType == value::ValueType::OBJECT && dynamic_cast<ast::NullNode*>(returnValue)))
                    {
                        if (!(expectedType == value::ValueType::FLOAT && actualType == value::ValueType::INT))
                        {
                            bool canAutoBox = false;
                            if (expectedType == value::ValueType::OBJECT)
                            {
                                if (::types::TypeConversionUtils::isBoxClassFor(actualType, validationReturnType))
                                {
                                    canAutoBox = true;
                                }

                                // MYT-281: arrays widen to Object on return, mirroring
                                // assignment / parameter passing.
                                if (expectedReturnType == "Object" &&
                                    actualType == value::ValueType::ARRAY)
                                {
                                    canAutoBox = true;
                                }
                            }

                            if (!canAutoBox && expectedType != value::ValueType::OBJECT &&
                                actualType == value::ValueType::OBJECT)
                            {
                                std::string actualClassName = ctx.typeInference.inferExpressionClassName(returnValue);
                                if (::types::TypeConversionUtils::isBoxClassFor(expectedType, actualClassName))
                                {
                                    canAutoBox = true;
                                }
                            }

                            if (!canAutoBox)
                            {
                                std::string actualTypeStr =
                                    ::types::TypeConversionUtils::getTypeDisplayName(actualType);
                                throw errors::TypeException(
                                    "Return type mismatch: expected " + expectedReturnType + " but got " + actualTypeStr,
                                    node->getLocation()
                                );
                            }
                        }
                    }
                }
                else if (expectedType == value::ValueType::OBJECT && actualType == value::ValueType::OBJECT)
                {
                    std::string actualClassName = ctx.typeInference.inferExpressionClassName(returnValue);

                    bool isGenericArrayReturn = (expectedReturnType == "Array" || expectedReturnType.find("Array<") == 0);
                    bool isConcreteArrayReturn = ::types::TypeConversionUtils::hasArraySuffix(actualClassName);

                    if (!(isGenericArrayReturn && isConcreteArrayReturn))
                    {
                        if (!actualClassName.empty() && expectedReturnType != "object")
                        {
                            bool isNullValue = ctx.typeInference.isEffectivelyNullLiteral(returnValue);
                            ctx.typeValidator.validateAssignment(
                                expectedType, validationReturnType,
                                actualType, actualClassName,
                                isNullValue, node->getLocation()
                            );
                        }
                    }
                }
                // MYT-278: ARRAY-vs-ARRAY needs element-type comparison via class name,
                // mirroring the assignment path.
                else if (expectedType == value::ValueType::ARRAY && actualType == value::ValueType::ARRAY)
                {
                    std::string actualClassName = ctx.typeInference.inferExpressionClassName(returnValue);

                    bool isGenericArrayReturn = (expectedReturnType == "Array" || expectedReturnType.find("Array<") == 0);
                    bool isConcreteArrayReturn = ::types::TypeConversionUtils::hasArraySuffix(actualClassName);

                    if (!(isGenericArrayReturn && isConcreteArrayReturn) && !actualClassName.empty())
                    {
                        // MYT-606: `return [new Dog()]` from an `Animal[]`
                        // function is checked like the declaration
                        // `Animal[] a = [new Dog()]` (MYT-137).
                        actualClassName = retypeArrayLiteralForTarget(ctx, returnValue,
                                                                      validationReturnType, actualClassName,
                                                                      node->getLocation());
                        bool isNullValue = ctx.typeInference.isEffectivelyNullLiteral(returnValue);
                        ctx.typeValidator.validateAssignment(
                            expectedType, validationReturnType,
                            actualType, actualClassName,
                            isNullValue, node->getLocation()
                        );
                    }
                }
            }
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

    // MYT-744: only an async body makes a Promise of its value. A plain one
    // that returned the value itself compiled, and `await` failed.
    void FunctionCompiler::requirePromise(ast::ASTNode* node, ast::ASTNode* returnValue,
                                          const std::string& returnType) const
    {
        if (ctx.functionFrameManager.currentFrame().isAsync ||
            !::types::BuiltinPromise::isNamedBy(returnType, ctx.env.get()))
        {
            return;
        }
        const value::ValueType actualType = ctx.typeInference.inferExpressionType(returnValue);
        std::string actualName = ctx.typeInference.inferExpressionClassName(returnValue);
        if (actualName.empty())
        {
            actualName = ::types::TypeConversionUtils::getTypeDisplayName(actualType);
        }
        const bool isUnknown = actualType == value::ValueType::VOID || actualType == value::ValueType::NULL_TYPE ||
            actualName == "object";
        if (!isUnknown && !::types::BuiltinPromise::isNamedBy(actualName, ctx.env.get()))
        {
            throw errors::TypeException(
                "Return type mismatch: expected " + returnType + " but got " + actualName + ". Return a " + returnType +
                    ", or make the " + (ctx.functionFrameManager.isInLambda() ? "lambda" : "function") + " async.",
                node->getLocation());
        }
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

        value::ValueType expectedType = declaredTypeToValueType(effectiveType);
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
            ExpectedTypeScope scope(ctx, ExpectedTypeScope::forOwnTarget(ctx, returnValue, returnType));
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
        if (frame.returnType == "auto")
        {
            return "";
        }
        const std::string declared = ::types::TypeConversionUtils::stripNullable(frame.returnType);
        std::string promiseInnerType;
        if (frame.isAsync && unwrapAsyncPromiseReturn(declared, promiseInnerType))
        {
            return promiseInnerType;
        }
        return declared;
    }
}
