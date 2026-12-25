#include "ClassCompiler.hpp"
#include "../types/NullFactKey.hpp"
#include "../types/BoxOperatorPlan.hpp"
#include "../types/GetClassIntrinsic.hpp"
#include "../analysis/EffectScan.hpp"
#include "../overload/StaticMemberOwner.hpp"
#include "CompoundRead.hpp"
#include "ElementRead.hpp"
#include "ElementTarget.hpp"
#include "ExpectedTypeScope.hpp"
#include "FieldAccessEmitter.hpp"
#include "FieldExistenceCheck.hpp"
#include "FieldStoreCheck.hpp"
#include "IntOperand.hpp"
#include "ValueFieldWriteBack.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include "../../bytecode/OpCode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"

namespace vm::compiler::visitors
{
    value::Value ClassCompiler::compileMemberAccess(ast::MemberAccessNode* node)
    {
        if (CompoundRead::emitFor(ctx, node))
        {
            return std::monostate{};
        }

        std::string memberName = node->getMemberName();
        bool isStaticAccess = node->getIsStaticAccess();

        if (isStaticAccess)
        {
            // Static field access: ClassName::fieldName
            std::string qualifiedName;
            if (auto* varNode = dynamic_cast<ast::VariableNode*>(node->getObject())) {
                qualifiedName = varNode->getName() + "::" + memberName;
            } else {
                qualifiedName = memberName;
            }
            FieldExistenceCheck(ctx).staticField(qualifiedName, node->getLocation());
            // MYT-608: read where the field is declared.
            size_t fieldNameIndex = ctx.program.getConstantPool().addString(
                overload::StaticMemberOwner::qualifiedStaticField(*ctx.env, qualifiedName));
            ctx.emitter.emitWithLocation(bytecode::OpCode::GET_STATIC, static_cast<uint64_t>(fieldNameIndex), node);
        }
        else
        {
            // .length is ARRAY_LENGTH unless the receiver's static type is a
            // class or interface (MYT-627: a class may declare a field named
            // `length`; it was compiled as an array length by its name and
            // failed with "ARRAY_LENGTH: Invalid array type"). An array, Object,
            // a type parameter or an untyped receiver keeps ARRAY_LENGTH, so
            // TypeInferenceEngine::inferMemberAccessType asks the same question.
            // Checked BEFORE the element-field path because array[index].length
            // must work for nested arrays, and .length is not a field.
            const bool isLength = memberName == "length" &&
                ctx.typeInference.staticArrayShape(node->getObject()) !=
                    types::TypeInferenceEngine::ArrayShape::NotArray &&
                types::boxOfPrimitive(ctx.typeInference.inferExpressionType(node->getObject())).empty();
            if (!isLength)
            {
                FieldExistenceCheck(ctx).instanceField(node->getObject(), memberName, node->getLocation());
            }
            if (isLength)
            {
                ElementRead::setTakesNull(node->getObject(), node->getIsSafe());
                node->getObject()->accept(ctx.visitor);
                // MYT-374: arr?.length short-circuits to null on a null array
                // instead of dereferencing it in ARRAY_LENGTH.
                if (node->getIsSafe())
                {
                    ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, node);
                    size_t safeJumpNull = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_NULL, node);
                    ctx.emitter.emitWithLocation(bytecode::OpCode::ARRAY_LENGTH, node);
                    size_t safeEndJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP, node);
                    ctx.emitter.patchJump(safeJumpNull);
                    ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);
                    ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, node);
                    ctx.emitter.patchJump(safeEndJump);
                }
                else
                {
                    ctx.emitter.emitWithLocation(bytecode::OpCode::ARRAY_LENGTH, node);
                }
            }
            // array[index].field pattern — one instruction, ARRAY_GET_FIELD.
            // Safe-nav (arr[i]?.field) is excluded so it falls through to the
            // regular path, which materialises arr[i] and null-checks the element.
            else if (!node->getIsSafe() && dynamic_cast<ast::IndexAccessNode*>(node->getObject()))
            {
                auto* indexAccessNode = dynamic_cast<ast::IndexAccessNode*>(node->getObject());
                indexAccessNode->getCollection()->accept(ctx.visitor);
                IntOperand::compile(ctx, indexAccessNode->getIndex(), "Array index");

                FieldAccessEmitter fields(ctx);
                fields.emit(bytecode::OpCode::ARRAY_GET_FIELD, memberName, fields.receiverType(indexAccessNode), node);
            }
            else
            {
                // Regular instance field access: object.fieldName
                ast::ASTNode* receiverNode = node->getObject();
                bool nonNullReceiver = isReceiverNonNullable(receiverNode);
                bool safe = node->getIsSafe();

                // Safe navigation (obj?.field) permits a nullable receiver and
                // short-circuits to null; only a plain '.' on a nullable
                // receiver is a hard error.
                if (!nonNullReceiver && !safe)
                {
                    throw errors::TypeException(
                        "Cannot access field '" + memberName + "' on nullable receiver. "
                        "Add a null check (if (x != null) { ... }) or change the receiver's declared type to non-nullable.",
                        node->getLocation()
                    );
                }

                ElementRead::setTakesNull(receiverNode, safe);
                receiverNode->accept(ctx.visitor);

                // MYT-374: desugar obj?.field to a DUP + JUMP_IF_NULL short-circuit.
                // On a null receiver: pop it and push null; otherwise fall through
                // to the normal GET_FIELD with a provably non-null receiver.
                size_t safeJumpNull = 0;
                if (safe)
                {
                    ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, node);
                    safeJumpNull = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_NULL, node);
                }

                emitFieldRead(receiverNode, memberName, node);

                // MYT-374: close the safe-navigation short-circuit.
                if (safe)
                {
                    size_t safeEndJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP, node);
                    ctx.emitter.patchJump(safeJumpNull);
                    ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);
                    ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, node);
                    ctx.emitter.patchJump(safeEndJump);
                }
            }
        }

        return std::monostate{};
    }

    // MYT-212: the receiver's static type picks the field, so a child that
    // redeclares it does not redirect the read to its own slot.
    void ClassCompiler::emitFieldRead(ast::ASTNode* receiver, const std::string& field, ast::ASTNode* site)
    {
        FieldAccessEmitter fields(ctx);
        const std::string type = fields.receiverType(receiver);
        const std::string owner = fields.declaringClass(type, field);
        if (owner.empty() || !dynamic_cast<ast::VariableNode*>(receiver))
        {
            fields.emit(bytecode::OpCode::GET_FIELD, field, type, site);
        }
        else
        {
            auto& constants = ctx.program.getConstantPool();
            ctx.emitter.emitWithLocation(bytecode::OpCode::GET_FIELD_TYPED,
                                         static_cast<uint64_t>(constants.addString(owner)),
                                         static_cast<uint64_t>(constants.addString(field)), site);
        }
        ctx.program.setLastInstructionFlags(bytecode::BytecodeProgram::INSTR_FLAG_NONNULL_RECEIVER);
    }

    value::Value ClassCompiler::compileMemberAssignment(ast::MemberAssignmentNode* node)
    {
        const std::string memberName = node->getMemberName();
        const bool safe = node->getIsSafe();
        ElementRead::setTakesNull(node->getObject(), safe);
        FieldExistenceCheck(ctx).instanceField(node->getObject(), memberName, node->getLocation());

        // array[index].field = value — one instruction, ARRAY_SET_FIELD.
        // Safe-nav targets (arr[i]?.field = value) fall through to the regular
        // path so the element is materialised and null-checked first.
        if (!safe && dynamic_cast<ast::IndexAccessNode*>(node->getObject()))
        {
            compileElementFieldAssignment(node);
            return std::monostate{};
        }

        // Regular member assignment: object.field = value
        ast::ASTNode* receiverNode = node->getObject();
        // Safe navigation (obj?.field = value) permits a nullable receiver
        // and skips the write (yielding null) when it is null.
        if (!isReceiverNonNullable(receiverNode) && !safe)
        {
            throw errors::TypeException(
                "Cannot assign field '" + memberName + "' on nullable receiver. "
                "Add a null check (if (x != null) { ... }) or change the receiver's declared type to non-nullable.",
                node->getLocation()
            );
        }

        const bool isValueObject = ValueFieldWriteBack(ctx).applies(receiverNode);
        const bool valueFirst = isValueObject &&
            analysis::EffectScan(ctx.typeInference).mayChangeState(node->getValue());
        std::optional<CompoundRead> read;
        if (ast::ASTNode* readNode = node->getCompoundRead(); CompoundRead::needed(readNode))
        {
            read.emplace(ctx, readNode, [this, node, valueFirst] { emitCompoundFieldRead(node, valueFirst); });
        }

        if (isValueObject)
        {
            compileValueObjectFieldAssignment(node, safe, valueFirst);
        }
        else
        {
            compileObjectFieldAssignment(node, safe);
        }
        return std::monostate{};
    }

    // The read half of `t.f op= v` when t is evaluated once. The value is
    // compiled with t on top of the stack, or with `valueFirst` the object t
    // is reached through.
    void ClassCompiler::emitCompoundFieldRead(ast::MemberAssignmentNode* node, bool valueFirst)
    {
        ast::ASTNode* readNode = node->getCompoundRead();
        if (valueFirst)
        {
            ValueFieldWriteBack(ctx).emitReceiverOf(node->getObject(), readNode);
        }
        else
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, readNode);
        }
        emitFieldRead(node->getObject(), node->getMemberName(), readNode);
    }

    // MYT-612: `value.field = v` on a value object changes a copy, which is
    // written back.
    void ClassCompiler::compileValueObjectFieldAssignment(ast::MemberAssignmentNode* node, bool safe,
                                                          bool valueFirst)
    {
        const std::string memberName = node->getMemberName();
        ast::ASTNode* receiverNode = node->getObject();
        if (safe)
        {
            throw errors::TypeException(
                "Cannot assign field '" + memberName + "' of a value-class variable through `?.`: "
                "check it for null first", node->getLocation());
        }
        ValueFieldWriteBack writeBack(ctx);
        const std::string receiverType = writeBack.fieldOwnerType(receiverNode);
        FieldStoreCheck(ctx).checkFinal(receiverType, memberName,
                                        FieldStoreCheck::isThisReceiver(receiverNode), node->getLocation());
        const auto emitValue = [&] {
            compileFieldValue(receiverType, memberName, node->getValue());
            FieldStoreCheck(ctx).checkStore(receiverType, memberName, node->getValue(), node->getLocation());
        };
        if (valueFirst)
        {
            writeBack.emitValueFirst(receiverNode, memberName, emitValue, node);
        }
        else
        {
            writeBack.emit(receiverNode, memberName, emitValue, node);
        }
        noteMemberStore(node);
    }

    // `array[index].field = value` (ARRAY_SET_FIELD).
    void ClassCompiler::compileElementFieldAssignment(ast::MemberAssignmentNode* node)
    {
        const std::string memberName = node->getMemberName();
        auto* indexAccessNode = dynamic_cast<ast::IndexAccessNode*>(node->getObject());
        const std::string receiverType = ctx.typeInference.inferExpressionClassName(indexAccessNode);
        FieldStoreCheck(ctx).checkFinal(receiverType, memberName, /*throughThis*/ false, node->getLocation());

        FieldAccessEmitter fields(ctx);
        ast::ASTNode* read = node->getCompoundRead();
        const ElementTarget target(ctx, node, read, [&] {
            fields.emit(bytecode::OpCode::ARRAY_GET_FIELD, memberName, fields.receiverType(indexAccessNode), read);
        });
        indexAccessNode->getCollection()->accept(ctx.visitor);
        target.keepArray();
        IntOperand::compile(ctx, indexAccessNode->getIndex(), "Array index");
        target.keepIndex();
        compileFieldValue(receiverType, memberName, node->getValue());
        FieldStoreCheck(ctx).checkStore(receiverType, memberName, node->getValue(), node->getLocation());
        target.emitStore([&] {
            fields.emit(bytecode::OpCode::ARRAY_SET_FIELD, memberName, receiverType, node);
        });
    }

    // `object.field = value` (or `object?.field = value`) on a reference object.
    void ClassCompiler::compileObjectFieldAssignment(ast::MemberAssignmentNode* node, bool safe)
    {
        const std::string memberName = node->getMemberName();
        ast::ASTNode* receiverNode = node->getObject();
        FieldStoreCheck(ctx).checkFinal(ctx.typeInference.inferExpressionClassName(receiverNode), memberName,
                                        FieldStoreCheck::isThisReceiver(receiverNode), node->getLocation());
        receiverNode->accept(ctx.visitor);

        // MYT-374: desugar obj?.field = value to a DUP + JUMP_IF_NULL short-circuit.
        size_t safeJumpNull = 0;
        if (safe)
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, node);
            safeJumpNull = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_NULL, node);
        }
        // MYT-749: a null receiver skips the value and what it assigns.
        const types::NullFlowState skipped = ctx.nullNarrowing.state();

        const std::string receiverType = ctx.typeInference.inferExpressionClassName(receiverNode);
        compileFieldValue(receiverType, memberName, node->getValue());
        FieldStoreCheck(ctx).checkStore(receiverType, memberName, node->getValue(), node->getLocation());
        noteMemberStore(node);

        FieldAccessEmitter fields(ctx);
        fields.emit(bytecode::OpCode::SET_FIELD, memberName, fields.receiverType(receiverNode), node);
        ctx.program.setLastInstructionFlags(bytecode::BytecodeProgram::INSTR_FLAG_NONNULL_RECEIVER);

        // MYT-374: close the safe-navigation short-circuit. On a null receiver
        // drop it and yield null instead of performing the write.
        if (safe)
        {
            size_t safeEndJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP, node);
            ctx.emitter.patchJump(safeJumpNull);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, node);
            ctx.emitter.patchJump(safeEndJump);
            ctx.nullNarrowing.join(skipped);
        }
    }

    // MYT-608: facts about the stored path (`this.f`, `x.f`) no longer hold.
    void ClassCompiler::noteMemberStore(ast::MemberAssignmentNode* node)
    {
        if (auto key = types::NullFactKey::ofAssigned(node))
        {
            ctx.nullNarrowing.store(*key, ctx.typeInference.isKnownNonNull(node->getValue()));
        }
    }

    void ClassCompiler::compileFieldValue(const std::string& receiverType, const std::string& fieldName,
                                          ast::ASTNode* value)
    {
        const FieldStoreCheck store(ctx);
        ElementRead::setTakesNull(value, store.takesNull(receiverType, fieldName));
        ExpectedTypeScope scope(ctx, store.literalContext(receiverType, fieldName, value));
        value->accept(ctx.visitor);
    }

    value::Value ClassCompiler::compileMethodCall(ast::MethodCallNode* node)
    {
        if (node->getIsStaticCall())
        {
            compileStaticMethodCall(node);
        }
        else if (types::GetClassIntrinsic::isGetClassCall(*node))
        {
            compileGetClassCall(node);
        }
        else if (node->getIsSafe())
        {
            // MYT-749: a null receiver skips the arguments and what they assign.
            const types::NullFlowState skipped = ctx.nullNarrowing.state();
            compileInstanceCallWithWriteBack(node);
            ctx.nullNarrowing.join(skipped);
        }
        else
        {
            compileInstanceCallWithWriteBack(node);
        }
        return std::monostate{};
    }
}
