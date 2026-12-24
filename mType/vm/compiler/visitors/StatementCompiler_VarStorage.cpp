#include "StatementCompiler.hpp"
#include "NullableValueCheck.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "VoidValueCheck.hpp"
#include "ArrayLiteralRetype.hpp"
#include "BoxUnboxing.hpp"
#include "FieldAccessEmitter.hpp"
#include "FieldExistenceCheck.hpp"
#include "FieldStoreCheck.hpp"
#include "InferredLocalType.hpp"
#include "NumericWidening.hpp"
#include "../overload/StaticMemberOwner.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "../../../errors/EnvironmentException.hpp"
#include "../../../errors/UndefinedException.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        // MYT-730: the declared type DECLARE_VAR records ("int", "Item?",
        // "int[]"), or "auto" when it is not known.
        std::string declaredTypeOf(const ast::AssignmentNode& node)
        {
            std::string name = node.getClassName();
            if (name.empty())
            {
                switch (node.getVariableType())
                {
                case value::ValueType::INT:
                case value::ValueType::FLOAT:
                case value::ValueType::BOOL:
                case value::ValueType::STRING:
                    name = ::types::TypeConversionUtils::getTypeDisplayName(node.getVariableType());
                    break;
                default:
                    return "auto";
                }
            }
            return node.isNullableType() && !name.ends_with('?') ? name + "?" : name;
        }
    }

    // MYT-608/609: the value of `name = value` is checked against the
    // variable's declared type, primitives included (`int x = 1; x = "s";`
    // and `x += 0.5` on an int are rejected, as in Java and C#), and a Box
    // value stored into a primitive variable is unboxed. An untyped variable
    // (VOID: an inference gap) is not checked.
    void StatementCompiler::validateReassignmentType(ast::AssignmentNode* node, const AssignmentTarget& target)
    {
        auto* value = node->getValue();
        // MYT-612: `x = quiet();` (quiet returns void) has no value.
        VoidValueCheck::requireValue(ctx, value);
        const value::ValueType targetType = target.checkedType();
        if (!value || targetType == value::ValueType::VOID)
        {
            return;
        }

        const value::ValueType valueType = ctx.typeInference.inferExpressionType(value);
        const std::string targetClassName = ctx.resolveGenericType(target.className);
        // MYT-606: `a = [new Dog()]` on an Animal[] is checked like the
        // declaration `Animal[] a = [new Dog()]` (MYT-137).
        const std::string valueClassName = retypeArrayLiteralForTarget(
            ctx, value, targetClassName,
            ctx.resolveGenericType(ctx.typeInference.inferExpressionClassName(value)), node->getLocation());

        ctx.typeValidator.validateAssignment(targetType, targetClassName, valueType, valueClassName,
                                             ctx.typeInference.isEffectivelyNullLiteral(value),
                                             node->getLocation(), target.nullable);
        // MYT-624: `b = a;` with a nullable `a` on a variable declared without
        // `?` (after the type check, so a wrong class is reported as that).
        if (!target.nullable)
        {
            NullableValueCheck::requireNonNull(
                ctx, value,
                targetClassName.empty() ? ::types::TypeConversionUtils::getTypeDisplayName(targetType)
                                        : targetClassName,
                node->getLocation());
        }
        if (targetType != value::ValueType::OBJECT)
        {
            BoxUnboxing::unboxTo(ctx, targetType, value, valueType, valueClassName);
        }
    }

    void StatementCompiler::emitVariableDeclaration(ast::AssignmentNode* node)
    {
        std::string name = node->getVariableName();
        value::ValueType varType = node->getVariableType();

        // Top-level pseudo-frame has scopeDepthStart=0 and localStartSlot=0.
        // Variables in anonymous blocks (scope depth > 2) should be locals
        // even at global scope, so they can be captured by lambdas.
        bool isInRealFunction = false;
        try {
            if (ctx.functionFrameManager.isInFunction()) {
                const auto& frame = ctx.functionFrameManager.currentFrame();

                if (frame.scopeDepthStart == 0 && frame.localStartSlot == 0) {
                    int depth = ctx.variableTracker.getCurrentScopeDepth();
                    if (depth > 3) {
                        isInRealFunction = true;
                    }
                    // MYT-XXX (top-level decl promotion): module-level decls
                    // (scope depth 2–3) are normally globals (DECLARE_VAR),
                    // but we promote them to entry-frame locals (STORE_LOCAL)
                    // when it's safe — eliminating LOAD_VAR/STORE_VAR helper
                    // calls in tight loops and unlocking non-boxed-mode JIT.
                    // Preconditions:
                    //   1. Not inside an imported file.
                    //   2. Not declared `final` — finality is enforced via the
                    //      DECLARE_VAR operand; locals don't track it.
                    //   3. NestedReferenceCollector did not bail out.
                    //   4. Name is not referenced from any nested callable body.
                    else if (!ctx.inImportedFile &&
                             !node->getIsFinal() &&
                             !ctx.nestedReferencesPessimistic &&
                             !ctx.namesReferencedByNestedNonLambdaFns.count(name))
                    {
                        isInRealFunction = true;
                    }
                    else {
                        isInRealFunction = false;
                    }
                } else {
                    isInRealFunction = true;
                }
            }
        } catch (...) {
            isInRealFunction = false;
        }

        if (isInRealFunction)
        {
            declareAndStoreLocal(node, varType, node->getClassName(), node->isNullableType());
            return;
        }

        if (ctx.globalRegistry.existsInCurrentScope(name, ctx.variableTracker.getCurrentScopeDepth()))
        {
            throw errors::EnvironmentException(
                "Variable '" + name + "' is already defined in this scope",
                node->getLocation()
            );
        }

        int scopeDepth = ctx.variableTracker.getCurrentScopeDepth();
        ctx.globalRegistry.registerGlobal(name, varType, node->getClassName(), scopeDepth, node->isNullableType(),
                                          node->getIsFinal());

        std::string typeName = node->getClassName().empty() ? "auto" : node->getClassName();
        vm::bytecode::BytecodeProgram::GlobalVariableMetadata globalMeta;
        globalMeta.name = name;
        globalMeta.typeName = typeName;
        globalMeta.type = varType;
        globalMeta.isFinal = node->getIsFinal();
        ctx.program.registerGlobalVariable(globalMeta);

        size_t nameIndex = ctx.program.getConstantPool().addString(name);
        size_t typeIndex = ctx.program.getConstantPool().addString(declaredTypeOf(*node));
        uint32_t isFinal = node->getIsFinal() ? 1 : 0;

        ctx.emitter.emitWithLocation(bytecode::OpCode::DECLARE_VAR,
                                     std::vector<uint64_t>{
                                         static_cast<uint64_t>(nameIndex),
                                         static_cast<uint64_t>(typeIndex),
                                         isFinal
                                     }, node);
    }

    void StatementCompiler::declareAndStoreLocal(ast::AssignmentNode* node, value::ValueType type,
                                                 const std::string& className, bool nullable)
    {
        const std::string& name = node->getVariableName();
        if (ctx.variableTracker.existsInCurrentScope(name))
        {
            throw errors::EnvironmentException(
                "Variable '" + name + "' is already defined in this scope",
                node->getLocation()
            );
        }

        // C# semantics: lambdas cannot shadow outer-scope captured variables.
        if (ctx.functionFrameManager.isInLambda())
        {
            for (const auto& capturedName : ctx.functionFrameManager.currentFrame().capturedVariableNames)
            {
                if (name == capturedName)
                {
                    throw errors::TypeException(
                        "Local variable '" + name + "' shadows outer scope variable. "
                        "Variable shadowing is not allowed in lambdas (C# semantics).",
                        node->getLocation());
                }
            }
        }

        ctx.variableTracker.declareLocal(name, type, className, nullable, node->getIsFinal());
        ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
        // MYT-608: a new variable of that name: no older fact applies to it.
        ctx.nullNarrowing.invalidate(name);

        const auto& frame = ctx.functionFrameManager.currentFrame();
        size_t relativeSlot = ctx.variableTracker.getNextLocalSlot() - 1 - frame.localStartSlot;
        size_t nameIndex = ctx.program.getConstantPool().addString(name);
        if (frame.scopeDepthStart == 0 && frame.localStartSlot == 0)
        {
            ctx.program.setTopLevelLocalName(relativeSlot, name);
        }
        ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL,
                                     static_cast<uint64_t>(relativeSlot),
                                     static_cast<uint64_t>(nameIndex), node);
    }

    void StatementCompiler::emitVariableReassignment(ast::AssignmentNode* node, const AssignmentTarget& target)
    {
        switch (target.kind)
        {
        case AssignmentTarget::Kind::StaticField:
            emitStaticFieldStore(node);
            return;
        case AssignmentTarget::Kind::Local:
            emitLocalStore(node, target);
            return;
        case AssignmentTarget::Kind::Field:
            emitFieldStore(node);
            return;
        case AssignmentTarget::Kind::Global:
        {
            if (ctx.globalRegistry.isFinal(node->getVariableName()))
            {
                throw errors::TypeException("Cannot assign to final variable '" + node->getVariableName() + "'",
                                            node->getLocation());
            }
            // MYT-606: `f = 2` on a float global stores a float.
            NumericWidening::widenTo(ctx, target.type, node->getValue());
            size_t nameIndex = ctx.program.getConstantPool().addString(node->getVariableName());
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_VAR, static_cast<uint64_t>(nameIndex), node);
            // MYT-608: facts about the stored name no longer hold.
            ctx.nullNarrowing.invalidate(node->getVariableName());
            return;
        }
        case AssignmentTarget::Kind::NewLocal:
        {
            // MYT-609: `x = value;` in a function declares x with the value's type.
            const InferredLocalType inferred = InferredLocalType::of(ctx, node);
            node->markDeclaresInferredLocal();  // MYT-612: for LambdaCaptureStability
            declareAndStoreLocal(node, inferred.type, inferred.className, inferred.nullable);
            ctx.variableTracker.markLastLocalInferred();
            return;
        }
        case AssignmentTarget::Kind::Undeclared:
            break;
        }
        throw errors::UndefinedException(
            "Cannot assign to undeclared variable '" + node->getVariableName() + "'. "
            "Did you forget to declare it with a type?",
            node->getLocation()
        );
    }

    // Static field assignment: ClassName::fieldName.
    void StatementCompiler::emitStaticFieldStore(ast::AssignmentNode* node)
    {
        const std::string& name = node->getVariableName();
        const size_t scope = name.rfind("::");
        FieldExistenceCheck(ctx).staticField(name, node->getLocation());
        FieldStoreCheck(ctx).checkStaticAccessFromGlobalScope(name.substr(0, scope), name.substr(scope + 2),
                                                              node->getLocation());
        FieldStoreCheck(ctx).checkStore(name.substr(0, scope), name.substr(scope + 2),
                                        node->getValue(), node->getLocation());
        // MYT-608: write where the field is declared (`Sub::COUNT` is Base's).
        emitSetStatic(overload::StaticMemberOwner::qualifiedStaticField(*ctx.env, name), node);
    }

    void StatementCompiler::emitSetStatic(const std::string& qualifiedName, ast::AssignmentNode* node)
    {
        if (ctx.currentStatement != node)
        {
            // SET_STATIC consumes the value; something reads it here.
            ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, node);
        }
        const size_t nameIndex = ctx.program.getConstantPool().addString(qualifiedName);
        ctx.emitter.emitWithLocation(bytecode::OpCode::SET_STATIC, static_cast<uint64_t>(nameIndex), node);
    }

    void StatementCompiler::emitLocalStore(ast::AssignmentNode* node, const AssignmentTarget& target)
    {
        const std::string& name = node->getVariableName();
        const size_t startSlot = ctx.functionFrameManager.currentFrame().localStartSlot;

        // MYT-247: reject reassignment of a final local at compile time.
        if (ctx.variableTracker.isLocalFinal(name, startSlot))
        {
            throw errors::TypeException(
                "Cannot reassign final local variable '" + name + "'",
                node->getLocation()
            );
        }

        // MYT-215: mark mutated so the lambda-capture-in-loop check can
        // reject the captures.
        ctx.variableTracker.markVariableAsMutated(target.relativeSlot + startSlot);

        // MYT-606: `f = 2` on a float local or captured variable stores a float.
        NumericWidening::widenTo(ctx, target.type, node->getValue());
        size_t nameIndex = ctx.program.getConstantPool().addString(name);
        ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL,
                                     static_cast<uint64_t>(target.relativeSlot),
                                     static_cast<uint64_t>(nameIndex), node);
        // MYT-608: facts about the stored name no longer hold.
        ctx.nullNarrowing.invalidate(name);
    }

    void StatementCompiler::emitFieldStore(ast::AssignmentNode* node)
    {
        const std::string& name = node->getVariableName();
        auto field = findAssignableField(name);
        const std::string& ownerName = field.ownField
            ? ctx.currentClassNode->getClassName()
            : field.declaringParent->getName();
        const bool isFinal = field.ownField ? field.ownField->getIsFinal() : field.inheritedField->isFinal();
        const bool isStatic = field.ownField ? field.ownField->getIsStatic() : field.inheritedField->isStatic();
        if (isFinal)
        {
            throw errors::TypeException(
                "Cannot modify final field '" + name + "' " +
                (field.ownField ? "of class '" : "inherited from class '") + ownerName + "'",
                node->getLocation()
            );
        }

        FieldStoreCheck(ctx).checkStore(ctx.currentClassNode->getClassName(), name,
                                        node->getValue(), node->getLocation());
        // MYT-608: the bare name is this field's key (`this.f`).
        ctx.nullNarrowing.invalidate(name);

        if (isStatic)
        {
            emitSetStatic(ownerName + "::" + name, node);
            return;
        }
        // Instance field: LOAD_LOCAL this, value, SET_FIELD. `this` is slot 0
        // of a method, but a lambda body's parameters come first and `this`
        // is a capture after them, so it is resolved as the read path does
        // (ExpressionCompiler::compileVariable).
        size_t thisSlot = ctx.variableTracker.resolveLocal("this",
            ctx.functionFrameManager.currentFrame().localStartSlot);
        if (thisSlot == SIZE_MAX)
        {
            thisSlot = 0;
        }
        ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(thisSlot), node);
        ctx.emitter.emitWithLocation(bytecode::OpCode::SWAP, node);
        FieldAccessEmitter(ctx).emit(bytecode::OpCode::SET_FIELD, name, ctx.currentClassNode->getClassName(), node);
    }
}
