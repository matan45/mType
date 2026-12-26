#include "StatementCompiler.hpp"
#include "NullableValueCheck.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "VoidValueCheck.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "ArrayLiteralRetype.hpp"
#include "BoxUnboxing.hpp"
#include "ConditionalBranches.hpp"
#include "ElementRead.hpp"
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

        validateNotRawGeneric(node);

        // PHASE 3: reassignment type validation runs AFTER value compilation so the
        // generic-function return-type cache is populated.

        if (value)
        {
            ElementRead::setTakesNull(value, targetTakesNull(*node, target));
            bool autoBoxed = compileAssignedValue(node, value, isReassignment, existingClassName);
            ctx.typeInference.endChain();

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
        std::string targetClassName = isReassignment ? existingClassName : node->getClassName();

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
            : ExpectedTypeScope::forOwnTarget(ctx, value, reassignmentTargetType(node, isReassignment,
                                                                                 existingClassName));
        ExpectedTypeScope scope(ctx, expected);
        ctx.typeInference.keepNullness(value);
        ctx.typeInference.goDownTo(value);
        value->accept(ctx.visitor);
        return false;
    }

    // The declared type of what `name = value` stores to: the local or global
    // resolveAssignmentTarget found, else a field. "" if unknown.
    std::string StatementCompiler::reassignmentTargetType(ast::AssignmentNode* node, bool isReassignment,
                                                          const std::string& existingClassName) const
    {
        if (isReassignment)
        {
            return existingClassName;
        }
        const auto [className, fieldName] = assignedField(node->getVariableName());
        return FieldStoreCheck(ctx).fieldTypeName(className, fieldName);
    }

    // The class and the name of the field `name = value` stores to: a static
    // one (`C::f`) or one of the current class. Empty when it is no field.
    std::pair<std::string, std::string> StatementCompiler::assignedField(const std::string& name) const
    {
        if (const size_t scope = name.rfind("::"); scope != std::string::npos)
        {
            return {name.substr(0, scope), name.substr(scope + 2)};
        }
        if (ctx.currentClassNode && findAssignableField(name))
        {
            return {ctx.currentClassNode->getClassName(), name};
        }
        return {};
    }

    bool StatementCompiler::targetTakesNull(const ast::AssignmentNode& node, const AssignmentTarget& target) const
    {
        if (node.getVariableType() != value::ValueType::VOID)
        {
            return node.isNullableType();
        }
        if (target.isVariable())
        {
            return target.nullable;
        }
        const auto [className, fieldName] = assignedField(node.getVariableName());
        return FieldStoreCheck(ctx).takesNull(className, fieldName);
    }

    void StatementCompiler::validateDeclarationValue(ast::AssignmentNode* node, ast::ASTNode* value, bool autoBoxed)
    {
        const types::TypeInferenceEngine::InferenceScope scope(ctx.typeInference);  // each check asks for the type
        // MYT-612: `int x = quiet();` (quiet returns void) has no value.
        VoidValueCheck::requireValue(ctx, value);
        const value::ValueType varType = node->getVariableType();
        validateAssignedValue({varType, node->getClassName(), node->isNullableType()}, value, node->getLocation());
        if (!autoBoxed)
        {
            BoxUnboxing::unboxTo(ctx, varType, value);
            // MYT-606: `float f = 2;` holds a float.
            NumericWidening::widenTo(ctx, varType, value);
        }
    }

    // The value a variable is declared with or assigned, against the
    // variable's type; every branch of a conditional expression (MYT-744).
    void StatementCompiler::validateAssignedValue(const AssignedType& target, ast::ASTNode* value,
                                                  const ast::SourceLocation& location) const
    {
        const auto check = [&](ast::ASTNode* assigned, const ast::SourceLocation& place) {
            const value::ValueType valueType = ctx.typeInference.inferExpressionType(assigned);
            // MYT-606: `a = [new Dog()]` on an Animal[] is checked like the
            // declaration `Animal[] a = [new Dog()]` (MYT-137).
            const std::string className = retypeArrayLiteralForTarget(
                ctx, assigned, target.className, ctx.typeInference.inferExpressionClassName(assigned), place);
            // MYT-600: generic arguments are compared for every value, not
            // only for a `new` of the declared class.
            ctx.typeValidator.validateAssignment(target.type, target.className, valueType, className,
                                                 ctx.typeInference.isEffectivelyNullLiteral(assigned), place,
                                                 target.nullable);
            // MYT-624: `Int b = a;` with a nullable `a`. After the type check,
            // so a value of the wrong class is reported as that.
            if (!target.nullable)
            {
                NullableValueCheck::requireNonNull(
                    ctx, assigned,
                    target.className.empty() ? ::types::TypeConversionUtils::getTypeDisplayName(target.type)
                                             : target.className,
                    place);
            }
        };
        ConditionalBranches::forEach(ctx, value, location, check);
    }
}
