#include "ClassCompiler.hpp"
#include "../types/NullFactKey.hpp"
#include "../types/GetClassIntrinsic.hpp"
#include "../overload/StaticMemberOwner.hpp"
#include "ExpectedTypeScope.hpp"
#include "FieldStoreCheck.hpp"
#include "ValueFieldWriteBack.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"

namespace vm::compiler::visitors
{
    value::Value ClassCompiler::compileMemberAccess(ast::MemberAccessNode* node)
    {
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
            // Checked BEFORE the SoA path because array[index].length must work
            // for nested arrays and .length is not a field of an SoA structure.
            if (memberName == "length" &&
                ctx.typeInference.staticArrayShape(node->getObject()) !=
                    types::TypeInferenceEngine::ArrayShape::NotArray)
            {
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
            // array[index].field pattern — SoA optimization via ARRAY_GET_FIELD.
            // Safe-nav (arr[i]?.field) is excluded so it falls through to the
            // regular path, which materialises arr[i] and null-checks the element.
            else if (!node->getIsSafe() && dynamic_cast<ast::IndexAccessNode*>(node->getObject()))
            {
                auto* indexAccessNode = dynamic_cast<ast::IndexAccessNode*>(node->getObject());
                indexAccessNode->getCollection()->accept(ctx.visitor);
                indexAccessNode->getIndex()->accept(ctx.visitor);

                // Fast path for SoA arrays (direct field access)
                size_t fieldNameIndex = ctx.program.getConstantPool().addString(memberName);
                ctx.emitter.emitWithLocation(bytecode::OpCode::ARRAY_GET_FIELD, static_cast<uint64_t>(fieldNameIndex), node);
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

                // MYT-212: when the receiver is a variable with a declared
                // class type and that class declares (or inherits) the field,
                // emit the static-binding variant so a child shadowing the
                // field doesn't redirect the read to the most-derived slot.
                std::string staticReceiverClass;
                if (auto* varNode = dynamic_cast<ast::VariableNode*>(receiverNode))
                {
                    const std::string& varName = varNode->getName();
                    std::string localClass = ctx.variableTracker.getLocalClassNameByName(varName);
                    if (!localClass.empty())
                    {
                        staticReceiverClass = ctx.resolveGenericType(localClass);
                    }
                    else
                    {
                        std::string globalClass = ctx.globalRegistry.getClassName(varName);
                        if (!globalClass.empty())
                        {
                            staticReceiverClass = ctx.resolveGenericType(globalClass);
                        }
                    }
                }

                bool emittedTyped = false;
                if (!staticReceiverClass.empty())
                {
                    auto classRegistry = ctx.env->getClassRegistry();
                    if (classRegistry)
                    {
                        std::string baseClass = staticReceiverClass;
                        size_t lt = baseClass.find('<');
                        if (lt != std::string::npos) baseClass = baseClass.substr(0, lt);

                        auto staticDef = classRegistry->findClass(baseClass);
                        if (staticDef && staticDef->getFieldOwnerInHierarchy(memberName, staticDef))
                        {
                            size_t classNameIndex = ctx.program.getConstantPool().addString(baseClass);
                            size_t fieldNameIndex = ctx.program.getConstantPool().addString(memberName);
                            ctx.emitter.emitWithLocation(bytecode::OpCode::GET_FIELD_TYPED,
                                std::vector<uint64_t>{
                                    static_cast<uint64_t>(classNameIndex),
                                    static_cast<uint64_t>(fieldNameIndex)
                                }, node);
                            ctx.program.setLastInstructionFlags(bytecode::BytecodeProgram::INSTR_FLAG_NONNULL_RECEIVER);
                            emittedTyped = true;
                        }
                    }
                }

                if (!emittedTyped)
                {
                    size_t fieldNameIndex = ctx.program.getConstantPool().addString(memberName);
                    ctx.emitter.emitWithLocation(bytecode::OpCode::GET_FIELD, static_cast<uint64_t>(fieldNameIndex), node);
                    ctx.program.setLastInstructionFlags(bytecode::BytecodeProgram::INSTR_FLAG_NONNULL_RECEIVER);
                }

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

    value::Value ClassCompiler::compileMemberAssignment(ast::MemberAssignmentNode* node)
    {
        const std::string memberName = node->getMemberName();
        const bool safe = node->getIsSafe();

        // array[index].field = value — SoA optimization via ARRAY_SET_FIELD.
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

        ValueFieldWriteBack writeBack(ctx);  // MYT-612: a value object is written back
        if (writeBack.applies(receiverNode))
        {
            if (safe)
            {
                throw errors::TypeException(
                    "Cannot assign field '" + memberName + "' of a value-class variable through `?.`: "
                    "check it for null first", node->getLocation());
            }
            const std::string receiverType = ctx.typeInference.inferExpressionClassName(receiverNode);
            FieldStoreCheck(ctx).checkFinal(receiverType, memberName,
                                            FieldStoreCheck::isThisReceiver(receiverNode), node->getLocation());
            writeBack.emit(receiverNode, memberName, [&] {
                compileFieldValue(receiverType, memberName, node->getValue());
                FieldStoreCheck(ctx).checkStore(receiverType, memberName, node->getValue(), node->getLocation());
            }, node);
            invalidateMemberFacts(receiverNode, memberName, false);
            return std::monostate{};
        }

        compileObjectFieldAssignment(node, safe);
        return std::monostate{};
    }

    // `array[index].field = value` (ARRAY_SET_FIELD, which leaves nothing).
    // MYT-612: as an expression its value is the field's new value: the value
    // is computed first and kept below the store's operands (it read a stray
    // stack value).
    void ClassCompiler::compileElementFieldAssignment(ast::MemberAssignmentNode* node)
    {
        const std::string memberName = node->getMemberName();
        auto* indexAccessNode = dynamic_cast<ast::IndexAccessNode*>(node->getObject());
        const std::string receiverType = ctx.typeInference.inferExpressionClassName(indexAccessNode);
        FieldStoreCheck(ctx).checkFinal(receiverType, memberName, /*throughThis*/ false, node->getLocation());
        const auto emitValue = [&] {
            compileFieldValue(receiverType, memberName, node->getValue());
            FieldStoreCheck(ctx).checkStore(receiverType, memberName, node->getValue(), node->getLocation());
        };
        if (ctx.currentStatement == node)
        {
            indexAccessNode->getCollection()->accept(ctx.visitor);
            indexAccessNode->getIndex()->accept(ctx.visitor);
            emitValue();
        }
        else
        {
            // [v v] -> [v arr v] -> [v arr i v]
            emitValue();
            ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, node);
            indexAccessNode->getCollection()->accept(ctx.visitor);
            ctx.emitter.emitWithLocation(bytecode::OpCode::SWAP, node);
            indexAccessNode->getIndex()->accept(ctx.visitor);
            ctx.emitter.emitWithLocation(bytecode::OpCode::SWAP, node);
        }
        size_t fieldNameIndex = ctx.program.getConstantPool().addString(memberName);
        ctx.emitter.emitWithLocation(bytecode::OpCode::ARRAY_SET_FIELD, static_cast<uint64_t>(fieldNameIndex), node);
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

        const std::string receiverType = ctx.typeInference.inferExpressionClassName(receiverNode);
        compileFieldValue(receiverType, memberName, node->getValue());
        FieldStoreCheck(ctx).checkStore(receiverType, memberName, node->getValue(), node->getLocation());
        invalidateMemberFacts(receiverNode, memberName, safe);

        size_t fieldNameIndex = ctx.program.getConstantPool().addString(memberName);
        ctx.emitter.emitWithLocation(bytecode::OpCode::SET_FIELD, static_cast<uint64_t>(fieldNameIndex), node);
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
        }
    }

    // MYT-608: facts about the stored path (`this.f`, `x.f`) no longer hold.
    void ClassCompiler::invalidateMemberFacts(ast::ASTNode* receiverNode, const std::string& memberName, bool safe)
    {
        if (auto key = types::NullFactKey::ofMember(receiverNode, memberName, safe))
        {
            ctx.nullNarrowing.invalidate(*key);
        }
    }

    void ClassCompiler::compileFieldValue(const std::string& receiverType, const std::string& fieldName,
                                          ast::ASTNode* value)
    {
        ExpectedTypeScope scope(ctx, FieldStoreCheck(ctx).literalContext(receiverType, fieldName, value));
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
        else
        {
            compileInstanceCallWithWriteBack(node);
        }
        return std::monostate{};
    }
}
