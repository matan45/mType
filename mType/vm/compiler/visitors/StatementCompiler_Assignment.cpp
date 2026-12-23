#include "StatementCompiler.hpp"
#include "NullableValueCheck.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "VoidValueCheck.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "ArrayLiteralRetype.hpp"
#include "BoxUnboxing.hpp"
#include "ExpectedTypeScope.hpp"
#include "FieldStoreCheck.hpp"
#include "NumericWidening.hpp"

namespace vm::compiler::visitors
{
    value::Value StatementCompiler::compileAssignment(ast::AssignmentNode* node)
    {
        std::string name = node->getVariableName();
        value::ValueType varType = node->getVariableType();
        auto* value = node->getValue();

        // MYT-608: a statement with a type always declares a variable; a
        // same-named global or outer local is shadowed, not reassigned.
        const AssignmentTarget target = varType == value::ValueType::VOID
            ? resolveAssignmentTarget(name) : AssignmentTarget{};
        const bool isReassignment = target.isVariable();
        const std::string existingClassName = isReassignment ? target.className : "";

        validateClassOrInterfaceType(node);
        validateLambdaAssignment(node, isReassignment, existingClassName);

        // PHASE 3: reassignment type validation runs AFTER value compilation so the
        // generic-function return-type cache is populated.

        if (value)
        {
            bool autoBoxed = compileAssignedValue(node, value, isReassignment, existingClassName);

            if (isReassignment)
            {
                validateReassignmentType(node, target);
            }
            else if (varType != value::ValueType::VOID)
            {
                validateDeclarationValue(node, value, autoBoxed);
            }
        }
        else
        {
            emitDefaultValue(node);
        }

        if (varType != value::ValueType::VOID)
        {
            emitVariableDeclaration(node);
        }
        else
        {
            emitVariableReassignment(node, target);
        }

        return std::monostate{};
    }

    // MYT-720: the value of a declaration without an initializer. A primitive
    // starts as its default, like a field or an array element; it held null
    // (`int n; n = n + 1;` was an "Invalid binary operation").
    void StatementCompiler::emitDefaultValue(ast::AssignmentNode* node)
    {
        auto& constants = ctx.program.getConstantPool();
        switch (node->getVariableType())
        {
        case value::ValueType::INT:
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_INT,
                                         static_cast<uint64_t>(constants.addInteger(0)), node);
            return;
        case value::ValueType::FLOAT:
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_FLOAT,
                                         static_cast<uint64_t>(constants.addFloat(0.0)), node);
            return;
        case value::ValueType::STRING:
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_STRING,
                                         static_cast<uint64_t>(constants.addString("")), node);
            return;
        case value::ValueType::BOOL:
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_BOOL, 0, node);
            return;
        default:
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, node);
        }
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

        // A declaration compiles its value under the declared type. MYT-606:
        // a reassignment does so only for an array literal, which then takes
        // the target's element type (`a = [new Dog()]` on an Animal[]).
        const types::ExpectedTypeContext expected = varType != value::ValueType::VOID
            ? types::ExpectedTypeContext(varType, targetClassName)
            : ExpectedTypeScope::forArrayLiteral(value, reassignmentTargetType(node, isReassignment,
                                                                              existingClassName));
        ExpectedTypeScope scope(ctx, expected);
        value->accept(ctx.visitor);
        return false;
    }

    // The declared type of what `name = value` stores to: a static field
    // (`C::f`), the local or global resolveAssignmentTarget found, else a
    // field of the current class. "" if unknown.
    std::string StatementCompiler::reassignmentTargetType(ast::AssignmentNode* node, bool isReassignment,
                                                          const std::string& existingClassName) const
    {
        const std::string& name = node->getVariableName();
        const size_t scope = name.rfind("::");
        if (scope != std::string::npos)
        {
            return FieldStoreCheck(ctx).fieldTypeName(name.substr(0, scope), name.substr(scope + 2));
        }
        if (isReassignment)
        {
            return existingClassName;
        }
        if (ctx.currentClassNode && findAssignableField(name))
        {
            return FieldStoreCheck(ctx).fieldTypeName(ctx.currentClassNode->getClassName(), name);
        }
        return "";
    }

    void StatementCompiler::validateDeclarationValue(ast::AssignmentNode* node, ast::ASTNode* value, bool autoBoxed)
    {
        // MYT-612: `int x = quiet();` (quiet returns void) has no value.
        VoidValueCheck::requireValue(ctx, value);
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
            valueClassName = retypeArrayLiteralForTarget(ctx, value, varClassName,
                                                         valueClassName, node->getLocation());

            // MYT-600: generic arguments are compared here for every value
            // (validateObjectTypeAssignment), not only for a `new` of the
            // declared class.
            ctx.typeValidator.validateAssignment(varType, varClassName, valueType,
                                                 valueClassName, isNullValue, node->getLocation(),
                                                 node->isNullableType());
        }

        // MYT-624: `Int b = a;` with a nullable `a` (only a literal null was
        // rejected). After the type check, so a value of the wrong class is
        // reported as that.
        if (!node->isNullableType())
        {
            NullableValueCheck::requireNonNull(
                ctx, value,
                varClassName.empty() ? ::types::TypeConversionUtils::getTypeDisplayName(varType) : varClassName,
                node->getLocation());
        }

        if (!autoBoxed && varType != value::ValueType::OBJECT)
        {
            BoxUnboxing::unboxTo(ctx, varType, value, valueType, valueClassName);
        }
        // MYT-606: `float f = 2;` holds a float.
        if (!autoBoxed)
        {
            NumericWidening::widenTo(ctx, varType, value);
        }
    }
}
