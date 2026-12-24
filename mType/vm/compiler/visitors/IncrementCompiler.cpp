#include "IncrementCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include "FieldAccessEmitter.hpp"
#include "FieldExistenceCheck.hpp"
#include "FieldStoreCheck.hpp"
#include "IntOperand.hpp"
#include "ValueFieldWriteBack.hpp"
#include "../overload/StaticMemberOwner.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../errors/TypeException.hpp"

namespace vm::compiler::visitors
{
    using bytecode::OpCode;

    IncrementCompiler::IncrementCompiler(CompilerContext& context)
        : ctx(context)
    {
    }

    bool IncrementCompiler::isIncrementOrDecrement(const ast::UnaryOpNode* unary)
    {
        return unary && (unary->getOperator() == token::TokenType::INCREMENT ||
                         unary->getOperator() == token::TokenType::DECREMENT);
    }

    void IncrementCompiler::compile(ast::UnaryOpNode* unary)
    {
        node = unary;
        valueRead = ctx.currentStatement != unary;
        postfix = unary->isPostfix();

        ast::ASTNode* operand = unary->getOperand();
        if (auto* variable = dynamic_cast<ast::VariableNode*>(operand))
        {
            compileName(variable);
            return;
        }
        if (auto* member = dynamic_cast<ast::MemberAccessNode*>(operand))
        {
            compileField(member->getObject(), member->getMemberName());
            return;
        }
        if (auto* element = dynamic_cast<ast::IndexAccessNode*>(operand))
        {
            compileElement(element);
            return;
        }
        const char* symbol = unary->getOperator() == token::TokenType::INCREMENT ? "++" : "--";
        throw errors::TypeException(std::string("The operand of '") + symbol +
                                        "' must be a variable, a field or an array element",
                                    unary->getLocation());
    }

    void IncrementCompiler::compileName(ast::VariableNode* variable)
    {
        const std::string& name = variable->getName();

        // `C::f`, or a static field of the class the code is in.
        std::string staticName = name.find("::") != std::string::npos ? name : "";
        if (staticName.empty() && ctx.currentClassNode)
        {
            for (const auto& field : ctx.currentClassNode->getFields())
            {
                auto* fieldNode = dynamic_cast<ast::FieldNode*>(field.get());
                if (fieldNode && fieldNode->getName() == name && fieldNode->getIsStatic())
                {
                    staticName = ctx.currentClassNode->getClassName() + "::" + name;
                    break;
                }
            }
        }
        if (!staticName.empty())
        {
            FieldExistenceCheck(ctx).staticField(staticName, node->getLocation());
            // MYT-608: a static field binds to its declaring class.
            compileStatic(overload::StaticMemberOwner::qualifiedStaticField(*ctx.env, staticName));
            return;
        }

        const uint64_t nameIndex = ctx.program.getConstantPool().addString(name);
        const size_t localSlot = ctx.variableTracker.resolveLocal(name, frameStart());
        if (localSlot == SIZE_MAX)
        {
            if (compileOwnField(name))
            {
                return;
            }
            // A global, or a field where `this` is not in reach: MYT-632, a
            // final field follows the rule of `this.n++` (no field: no check).
            if (ctx.currentClassNode)
            {
                FieldStoreCheck(ctx).checkFinal(ctx.currentClassNode->getClassName(), name, /*throughThis*/ true,
                                                node->getLocation());
            }
            compileStoreLeavesValue(OpCode::LOAD_VAR, OpCode::STORE_VAR, nameIndex, nameIndex, false);
            return;
        }

        // MYT-247: reject ++/-- on a final local at compile time.
        if (ctx.variableTracker.isLocalFinal(name, frameStart()))
        {
            throw errors::TypeException("Cannot increment/decrement final local variable '" + name + "'",
                                        node->getLocation());
        }
        // MYT-215: ++/-- mutates the slot.
        ctx.variableTracker.markVariableAsMutated(localSlot + frameStart());
        compileStoreLeavesValue(OpCode::LOAD_LOCAL, OpCode::STORE_LOCAL, localSlot, nameIndex, true);
    }

    bool IncrementCompiler::compileOwnField(const std::string& name)
    {
        const auto current = ctx.currentClassNode ? ctx.env->findClass(ctx.currentClassNode->getClassName()) : nullptr;
        const auto owner = current ? current->getFieldOwnerInHierarchy(name, current) : nullptr;
        if (!owner)
        {
            return false;
        }
        if (owner->getField(name)->isStatic())
        {
            compileStatic(owner->getName() + "::" + name);
            return true;
        }
        if (!ctx.inInstanceMethod || ctx.variableTracker.resolveLocal("this", frameStart()) == SIZE_MAX)
        {
            return false;
        }
        ast::VariableNode self("this", node->getLocation());
        compileField(&self, name);
        return true;
    }

    void IncrementCompiler::compileStatic(const std::string& qualifiedName)
    {
        const uint64_t nameIndex = ctx.program.getConstantPool().addString(qualifiedName);
        ctx.emitter.emitWithLocation(OpCode::GET_STATIC, nameIndex, node);
        // SET_STATIC consumes the value: the one read is copied first.
        if (valueRead && postfix)
        {
            emit(OpCode::DUP);
        }
        emitStep();
        if (valueRead && !postfix)
        {
            emit(OpCode::DUP);
        }
        ctx.emitter.emitWithLocation(OpCode::SET_STATIC, nameIndex, node);
    }

    void IncrementCompiler::compileStoreLeavesValue(OpCode load, OpCode store, uint64_t operand,
                                                    uint64_t nameIndex, bool storeHasName)
    {
        // The store leaves the new value; postfix keeps the old one under it.
        const bool keepOld = valueRead && postfix;
        ctx.emitter.emitWithLocation(load, operand, node);
        if (keepOld)
        {
            emit(OpCode::DUP);
        }
        emitStep();
        if (storeHasName)
        {
            ctx.emitter.emitWithLocation(store, operand, nameIndex, node);
        }
        else
        {
            ctx.emitter.emitWithLocation(store, operand, node);
        }
        if (keepOld)
        {
            emit(OpCode::POP);
        }
    }

    void IncrementCompiler::compileField(ast::ASTNode* receiver, const std::string& fieldName)
    {
        FieldExistenceCheck(ctx).instanceField(receiver, fieldName, node->getLocation());
        // MYT-612: `obj.field++` writes the field, so a nullable receiver is
        // rejected as for `obj.field = v`.
        if (ctx.typeInference.inferExpressionNullable(receiver))
        {
            throw errors::TypeException(
                "Cannot assign field '" + fieldName + "' on nullable receiver. "
                "Add a null check (if (x != null) { ... }) or change the receiver's declared type to non-nullable.",
                node->getLocation());
        }
        // MYT-632: as for `obj.field = v`.
        FieldStoreCheck(ctx).checkFinal(ctx.typeInference.inferExpressionClassName(receiver), fieldName,
                                        FieldStoreCheck::isThisReceiver(receiver), node->getLocation());

        static const std::string oldName = "__increment_old__";
        const bool keepOld = valueRead && postfix;
        const size_t oldSlot = keepOld ? declareTemporary(oldName) : 0;
        const FieldAccessEmitter fields(ctx);
        const std::string receiverType = fields.receiverType(receiver);
        // [object] -> [object, changed field value]
        const auto emitChangedField = [&] {
            emit(OpCode::DUP);
            fields.emit(OpCode::GET_FIELD, fieldName, receiverType, node);
            if (keepOld)
            {
                emitSlot(OpCode::STORE_LOCAL, oldSlot);  // leaves what it stored
            }
            emitStep();
        };

        // MYT-612: `p.x++` on a value object writes the changed copy back.
        ValueFieldWriteBack writeBack(ctx);
        if (writeBack.applies(receiver))
        {
            writeBack.emit(receiver, fieldName, emitChangedField, node);
        }
        else
        {
            receiver->accept(ctx.visitor);
            emitChangedField();
            // SET_FIELD pops the value, then the object; it leaves the value.
            fields.emit(OpCode::SET_FIELD, fieldName, receiverType, node);
        }
        if (keepOld)
        {
            emit(OpCode::POP);
            emitSlot(OpCode::LOAD_LOCAL, oldSlot);
            releaseTemporary(oldName);
        }
    }

    void IncrementCompiler::compileElement(ast::IndexAccessNode* element)
    {
        static const std::string arrayName = "__increment_array__";
        static const std::string indexName = "__increment_index__";
        static const std::string valueName = "__increment_value__";
        const size_t arraySlot = declareTemporary(arrayName);
        const size_t indexSlot = declareTemporary(indexName);
        const size_t valueSlot = valueRead ? declareTemporary(valueName) : 0;

        // The array and the index are evaluated once. A local store leaves
        // what it stored: [array, index] stay for ARRAY_SET.
        element->getCollection()->accept(ctx.visitor);
        emitSlot(OpCode::STORE_LOCAL, arraySlot);
        IntOperand::compile(ctx, element->getIndex(), "Array index");
        emitSlot(OpCode::STORE_LOCAL, indexSlot);
        emitSlot(OpCode::LOAD_LOCAL, arraySlot);
        emitSlot(OpCode::LOAD_LOCAL, indexSlot);
        ctx.emitter.emitWithLocation(OpCode::ARRAY_GET, node);
        if (valueRead && postfix)
        {
            emitSlot(OpCode::STORE_LOCAL, valueSlot);
        }
        emitStep();
        if (valueRead && !postfix)
        {
            emitSlot(OpCode::STORE_LOCAL, valueSlot);
        }
        // ARRAY_SET consumes array, index and value.
        ctx.emitter.emitWithLocation(OpCode::ARRAY_SET, node);
        if (valueRead)
        {
            emitSlot(OpCode::LOAD_LOCAL, valueSlot);
            releaseTemporary(valueName);
        }
        releaseTemporary(indexName);
        releaseTemporary(arrayName);
    }

    void IncrementCompiler::emit(OpCode opcode)
    {
        ctx.emitter.emitWithLocation(opcode, node);
    }

    void IncrementCompiler::emitSlot(OpCode opcode, size_t slot)
    {
        ctx.emitter.emitWithLocation(opcode, static_cast<uint64_t>(slot), node);
    }

    void IncrementCompiler::emitStep()
    {
        emit(ctx.emitter.getUnaryOpCode(node->getOperator()));
    }

    size_t IncrementCompiler::frameStart() const
    {
        return ctx.functionFrameManager.isInFunction() ? ctx.functionFrameManager.currentFrame().localStartSlot : 0;
    }

    size_t IncrementCompiler::declareTemporary(const std::string& name)
    {
        ctx.variableTracker.declareLocal(name, value::ValueType::OBJECT, "");
        ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
        return ctx.variableTracker.getNextLocalSlot() - 1 - frameStart();
    }

    void IncrementCompiler::releaseTemporary(const std::string& name)
    {
        ctx.variableTracker.releaseLastLocal(name);
    }
}
