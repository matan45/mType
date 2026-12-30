#include "IncrementCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>
#include "ArrayOperand.hpp"
#include "BoxUnboxing.hpp"
#include "ElementRead.hpp"
#include "FieldAccessEmitter.hpp"
#include "FieldExistenceCheck.hpp"
#include "FieldStoreCheck.hpp"
#include "IntOperand.hpp"
#include "NumericOperand.hpp"
#include "TemporaryLocal.hpp"
#include "ValueFieldWriteBack.hpp"
#include "../overload/StaticMemberOwner.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAccessNode.hpp"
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
        const std::string symbol = unary->getOperator() == token::TokenType::INCREMENT ? "++" : "--";
        boxClass = NumericOperand::boxClass(ctx, operand, symbol);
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
            compileElement(element, [&] { ElementRead::emit(ctx, element, node); }, [this] { emit(OpCode::ARRAY_SET); });
            return;
        }
        if (auto* superField = dynamic_cast<ast::SuperMemberAccessNode*>(operand))
        {
            compileSuperField(superField);
            return;
        }
        throw errors::TypeException("The operand of '" + symbol +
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
            if (ctx.globalRegistry.isFinal(name))
            {
                throw errors::TypeException("Cannot assign to final variable '" + name + "'", node->getLocation());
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
        emitStepForConsumingStore();
        ctx.emitter.emitWithLocation(OpCode::SET_STATIC, nameIndex, node);
    }

    void IncrementCompiler::compileSuperField(ast::SuperMemberAccessNode* member)
    {
        const std::string& name = member->getMemberName();
        const std::string className = ctx.currentClassNode ? ctx.currentClassNode->getClassName() : "";
        const auto current = ctx.env->findClass(className);
        FieldStoreCheck(ctx).checkFinal(current ? current->getParentClassName() : "", name, /*throughThis*/ false,
                                        node->getLocation());
        member->accept(ctx.visitor);
        emitStepForConsumingStore();
        auto& constants = ctx.program.getConstantPool();
        ctx.emitter.emitWithLocation(OpCode::SUPER_SET_FIELD,
                                     std::vector<uint64_t>{static_cast<uint64_t>(constants.addString(className)),
                                                           static_cast<uint64_t>(constants.addString(name))},
                                     node);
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

    void IncrementCompiler::requireWritableField(ast::ASTNode* receiver, const std::string& fieldName) const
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
    }

    void IncrementCompiler::compileField(ast::ASTNode* receiver, const std::string& fieldName)
    {
        requireWritableField(receiver, fieldName);
        const FieldAccessEmitter fields(ctx);
        const std::string receiverType = fields.receiverType(receiver);
        ValueFieldWriteBack writeBack(ctx);
        if (auto* element = dynamic_cast<ast::IndexAccessNode*>(receiver); element && writeBack.applies(receiver))
        {
            // `a[i].x++` on a value object: as for `a[i].x += 1`, the array
            // store changes the element in place.
            const auto emitAccess = [&](OpCode opcode) {
                return [&, opcode] { fields.emit(opcode, fieldName, receiverType, node); };
            };
            compileElement(element, emitAccess(OpCode::ARRAY_GET_FIELD), emitAccess(OpCode::ARRAY_SET_FIELD));
            return;
        }

        std::optional<TemporaryLocal> old;
        if (valueRead && postfix)
        {
            old.emplace(ctx, "$increment_old", node);
        }
        // [object] -> [object, changed field value]
        const auto emitChangedField = [&] {
            emit(OpCode::DUP);
            fields.emit(OpCode::GET_FIELD, fieldName, receiverType, node);
            if (old)
            {
                old->store();
            }
            emitStep();
        };

        // MYT-612: `p.x++` on a value object writes the changed copy back.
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
        if (old)
        {
            emit(OpCode::POP);
            old->load();
        }
    }

    void IncrementCompiler::compileElement(ast::IndexAccessNode* element, const std::function<void()>& emitGet,
                                           const std::function<void()>& emitSet)
    {
        const TemporaryLocal array(ctx, "$increment_array", node);
        const TemporaryLocal index(ctx, "$increment_index", node);
        std::optional<TemporaryLocal> value;
        if (valueRead)
        {
            value.emplace(ctx, "$increment_value", node);
        }

        // The array and the index are evaluated once. A local store leaves
        // what it stored: [array, index] stay for the store.
        ArrayOperand::compile(ctx, element->getCollection());
        array.store();
        IntOperand::compile(ctx, element->getIndex(), "Array index");
        index.store();
        array.load();
        index.load();
        emitGet();
        if (value && postfix)
        {
            value->store();
        }
        emitStep();
        if (value && !postfix)
        {
            value->store();
        }
        // The store consumes array, index and value.
        emitSet();
        if (value)
        {
            value->load();
        }
    }

    void IncrementCompiler::emitStepForConsumingStore()
    {
        if (valueRead && postfix)
        {
            emit(OpCode::DUP);
        }
        emitStep();
        if (valueRead && !postfix)
        {
            emit(OpCode::DUP);
        }
    }

    void IncrementCompiler::emit(OpCode opcode)
    {
        ctx.emitter.emitWithLocation(opcode, node);
    }

    void IncrementCompiler::emitStep()
    {
        if (!boxClass.empty())
        {
            BoxUnboxing::emitGetValue(ctx, node);
        }
        emit(ctx.emitter.getUnaryOpCode(node->getOperator()));
        if (!boxClass.empty())
        {
            BoxUnboxing::emitBox(ctx, boxClass, node);
        }
    }

    size_t IncrementCompiler::frameStart() const
    {
        return ctx.functionFrameManager.isInFunction() ? ctx.functionFrameManager.currentFrame().localStartSlot : 0;
    }
}
