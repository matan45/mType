#include "StatementCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "ArrayLiteralRetype.hpp"

namespace vm::compiler::visitors
{
    value::Value StatementCompiler::compileAssignment(ast::AssignmentNode* node)
    {
        std::string name = node->getVariableName();
        value::ValueType varType = node->getVariableType();
        auto* value = node->getValue();

        std::string existingClassName;
        bool isReassignment = detectReassignment(name, existingClassName);

        validateClassOrInterfaceType(node);
        validateLambdaAssignment(node, isReassignment, existingClassName);

        // PHASE 3: reassignment type validation runs AFTER value compilation so the
        // generic-function return-type cache is populated.

        if (value)
        {
            bool autoBoxed = compileAssignedValue(node, value, isReassignment, existingClassName);

            if (isReassignment)
            {
                validateReassignmentType(node, existingClassName);
            }
            else if (varType != value::ValueType::VOID)
            {
                validateDeclarationValue(node, value, autoBoxed);
            }
        }
        else
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, node);
        }

        if (varType != value::ValueType::VOID)
        {
            emitVariableDeclaration(node);
        }
        else
        {
            emitVariableReassignment(node, isReassignment);
        }

        return std::monostate{};
    }

    // Compiles the assigned value: boxed into the target Box type when that
    // applies, otherwise under an expected-type context for the target.
    // Returns true when the value was auto-boxed.
    bool StatementCompiler::compileAssignedValue(ast::AssignmentNode* node, ast::ASTNode* value,
                                                 bool isReassignment, const std::string& existingClassName)
    {
        value::ValueType varType = node->getVariableType();
        std::string targetClassName = isReassignment ? existingClassName : ctx.resolveGenericType(node->getClassName());

        bool shouldAutoBox = false;
        if (!targetClassName.empty())
        {
            if (varType == value::ValueType::OBJECT)
            {
                shouldAutoBox = true;
            }
            else if (isReassignment)
            {
                shouldAutoBox = (targetClassName == "Int" || targetClassName == "Float" ||
                                targetClassName == "Bool" || targetClassName == "String");
            }
        }

        if (shouldAutoBox && tryEmitAutoBoxing(value, targetClassName))
        {
            return true;
        }

        bool pushedContext = false;
        if (varType != value::ValueType::VOID)
        {
            types::ExpectedTypeContext expectedCtx(varType, targetClassName);
            ctx.pushExpectedTypeContext(expectedCtx);
            pushedContext = true;
        }

        value->accept(ctx.visitor);

        if (pushedContext)
        {
            ctx.popExpectedTypeContext();
        }
        return false;
    }

    void StatementCompiler::validateDeclarationValue(ast::AssignmentNode* node, ast::ASTNode* value, bool autoBoxed)
    {
        value::ValueType varType = node->getVariableType();
        value::ValueType valueType = ctx.typeInference.inferExpressionType(value);
        std::string varClassName = ctx.resolveGenericType(node->getClassName());
        std::string valueClassName = ctx.resolveGenericType(ctx.typeInference.inferExpressionClassName(value));
        bool isNullValue = ctx.typeInference.isEffectivelyNullLiteral(value);

        bool canAutoBox = autoBoxed;
        if (!canAutoBox && varType == value::ValueType::OBJECT &&
            ((varClassName == "Int" && valueType == value::ValueType::INT) ||
             (varClassName == "Float" && valueType == value::ValueType::FLOAT) ||
             (varClassName == "Bool" && valueType == value::ValueType::BOOL) ||
             (varClassName == "String" && valueType == value::ValueType::STRING)))
        {
            canAutoBox = true;
        }

        if (!canAutoBox)
        {
            valueClassName = retypeArrayLiteralForTarget(ctx.typeValidator, value, varClassName,
                                                         valueClassName, node->getLocation());

            // MYT-600: generic arguments are compared here for every value
            // (validateObjectTypeAssignment), not only for a `new` of the
            // declared class.
            ctx.typeValidator.validateAssignment(varType, varClassName, valueType,
                                                 valueClassName, isNullValue, node->getLocation(),
                                                 node->isNullableType());
        }

        if (!autoBoxed && varType != value::ValueType::OBJECT)
        {
            emitDeclarationAutoUnbox(value, varType, valueType, valueClassName);
        }
    }

    // Auto-unbox: Box-typed value into a primitive-typed variable.
    void StatementCompiler::emitDeclarationAutoUnbox(ast::ASTNode* value, value::ValueType varType,
                                                     value::ValueType valueType, const std::string& valueClassName)
    {
        if (valueType != value::ValueType::OBJECT)
        {
            return;
        }

        if ((varType == value::ValueType::INT && valueClassName == "Int") ||
            (varType == value::ValueType::FLOAT && valueClassName == "Float") ||
            (varType == value::ValueType::BOOL && valueClassName == "Bool") ||
            (varType == value::ValueType::STRING && valueClassName == "String"))
        {
            size_t methodNameIndex = ctx.program.getConstantPool().addString("getValue");
            ctx.emitter.emitWithLocation(bytecode::OpCode::CALL_METHOD,
                                         static_cast<uint64_t>(methodNameIndex),
                                         0u,
                                         value);
        }
    }
}
