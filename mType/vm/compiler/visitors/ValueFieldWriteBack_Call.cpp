#include "ValueFieldWriteBack.hpp"
#include "FieldAccessEmitter.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include "CompilerContext.hpp"
#include "../analysis/ValueThisMutation.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/FieldDefinition.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

// MYT-631: a call, on a value object, of a method that changes `this`.
//
// The call runs on an instance built from the value object. When the method
// assigns a field of `this`, the instance is turned back into a value object
// afterwards and stored where the receiver came from, as `p.x = v` is
// (MYT-612, ValueFieldWriteBack.cpp). It used to be dropped, so `p.bump()`
// changed nothing the caller could see.
namespace vm::compiler::visitors
{
    namespace
    {
        bool isThis(ast::ASTNode* node)
        {
            auto* variable = dynamic_cast<ast::VariableNode*>(node);
            return variable && variable->getName() == "this";
        }
    }

    bool ValueFieldWriteBack::appliesToCall(ast::MethodCallNode* call) const
    {
        ast::ASTNode* receiver = call->getObject();
        auto classDef = ctx.env->findClass(valueClassOf(receiver));
        if (!classDef || !storable(receiver) ||
            !analysis::ValueThisMutation::hasMutatingMethod(*classDef, call->getMethodName()))
        {
            return false;
        }
        const std::string blocked = finalTargetOf(receiver);
        if (!blocked.empty())
        {
            throw errors::TypeException(
                "Cannot call '" + call->getMethodName() + "' on " + blocked + ": the method changes the "
                "value object, and what is final keeps its value. Copy the value to a variable that is not "
                "final and call the method there.", call->getLocation());
        }
        return true;
    }

    std::string ValueFieldWriteBack::finalTargetOf(ast::ASTNode* target) const
    {
        // Through fields of value objects, down to what they are stored in.
        while (auto* member = dynamic_cast<ast::MemberAccessNode*>(target))
        {
            if (isFinalField(member->getObject(), member->getMemberName()))
            {
                return "final field '" + member->getMemberName() + "'";
            }
            if (!isValueObject(member->getObject()))
            {
                return "";  // stored into a reference object: nothing else changes
            }
            target = member->getObject();
        }
        auto* variable = dynamic_cast<ast::VariableNode*>(target);
        if (!variable)
        {
            return "";
        }
        const std::string& name = variable->getName();
        if (ctx.variableTracker.resolveLocal(name, frameStart()) != SIZE_MAX)
        {
            return ctx.variableTracker.isLocalFinal(name, frameStart()) ? "final variable '" + name + "'" : "";
        }
        return isFinalField(nullptr, name) ? "final field '" + name + "'" : "";
    }

    bool ValueFieldWriteBack::isFinalField(ast::ASTNode* owner, const std::string& field) const
    {
        const bool ownObject = !owner || isThis(owner);
        std::string className;
        std::string fieldName = field;
        const size_t qualifier = field.rfind("::");
        if (!owner && qualifier != std::string::npos)
        {
            className = field.substr(0, qualifier);  // `Registry::total`
            fieldName = field.substr(qualifier + 2);
        }
        else if (ownObject)
        {
            // Also in a constructor: a final field takes one store, and the
            // value object is in it already.
            className = ctx.currentClassNode ? ctx.currentClassNode->getClassName() : "";
        }
        else
        {
            className = ::types::TypeConversionUtils::stripNullable(ctx.typeInference.inferExpressionClassName(owner));
            className = className.substr(0, className.find('<'));
        }
        auto classDef = className.empty() ? nullptr : ctx.env->findClass(className);
        auto fieldDef = classDef ? classDef->getFieldInHierarchy(fieldName) : nullptr;
        return fieldDef && fieldDef->isFinal();
    }

    bool ValueFieldWriteBack::storable(ast::ASTNode* target) const
    {
        if (auto* variable = dynamic_cast<ast::VariableNode*>(target))
        {
            return variable->getName() != "this";
        }
        if (auto* member = dynamic_cast<ast::MemberAccessNode*>(target))
        {
            if (member->getIsStaticAccess() || member->getIsSafe())
            {
                return false;
            }
            // A field of a value object is stored by replacing that object.
            return !isValueObject(member->getObject()) || storable(member->getObject());
        }
        // An element of something known to be an array (ARRAY_SET stores it).
        auto* element = dynamic_cast<ast::IndexAccessNode*>(target);
        return element && ::types::TypeConversionUtils::hasArraySuffix(::types::TypeConversionUtils::stripNullable(
                              ctx.typeInference.inferExpressionClassName(element->getCollection())));
    }

    void ValueFieldWriteBack::emitCall(ast::MethodCallNode* call, const Emit& emitCallOnReceiver)
    {
        // A result somebody reads waits in a compiler temporary while the
        // receiver is stored back.
        static const std::string resultName = "__value_call_result__";
        const bool resultRead = ctx.currentStatement != call;
        const size_t resultSlot = resultRead ? declareTemporary(resultName) : 0;

        const bool left = emitReplace(call->getObject(), [&] {
            // value object -> instance; one copy is the call's receiver, the
            // other is turned back into a value object after the call.
            ctx.emitter.emitWithLocation(bytecode::OpCode::VALUE_TO_OBJECT, call);
            ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, call);
            emitCallOnReceiver();
            if (resultRead)
            {
                // A local store leaves what it stored.
                ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(resultSlot), call);
            }
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, call);
            ctx.emitter.emitWithLocation(bytecode::OpCode::OBJECT_TO_VALUE, call);
        }, call);
        if (!resultRead)
        {
            // A call statement leaves one value: what the store left stands
            // in for the result (an array store leaves nothing).
            if (!left)
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, call);
            }
            return;
        }
        if (left)
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, call);
        }
        ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(resultSlot), call);
        releaseTemporary(resultName);
    }

    size_t ValueFieldWriteBack::declareTemporary(const std::string& name)
    {
        ctx.variableTracker.declareLocal(name, value::ValueType::OBJECT, "");
        ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
        return ctx.variableTracker.getNextLocalSlot() - 1 - frameStart();
    }

    void ValueFieldWriteBack::releaseTemporary(const std::string& name)
    {
        ctx.variableTracker.releaseLastLocal(name);
    }

    void ValueFieldWriteBack::emitReplaceElement(ast::IndexAccessNode* element, const Emit& emitChanged,
                                                 ast::ASTNode* site)
    {
        static const std::string arrayName = "__value_call_array__";
        static const std::string indexName = "__value_call_index__";
        static const std::string valueName = "__value_call_element__";
        const auto slot = [](size_t index) { return static_cast<uint64_t>(index); };
        const size_t arraySlot = declareTemporary(arrayName);
        const size_t indexSlot = declareTemporary(indexName);
        const size_t valueSlot = declareTemporary(valueName);

        // A local store leaves what it stored: array and index stay on the
        // stack for the read.
        element->getCollection()->accept(ctx.visitor);
        ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, slot(arraySlot), site);
        element->getIndex()->accept(ctx.visitor);
        ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, slot(indexSlot), site);
        ctx.emitter.emitWithLocation(bytecode::OpCode::ARRAY_GET, site);
        emitChanged();
        ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, slot(valueSlot), site);
        ctx.emitter.emitWithLocation(bytecode::OpCode::POP, site);
        ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, slot(arraySlot), site);
        ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, slot(indexSlot), site);
        ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, slot(valueSlot), site);
        ctx.emitter.emitWithLocation(bytecode::OpCode::ARRAY_SET, site);

        releaseTemporary(valueName);
        releaseTemporary(indexName);
        releaseTemporary(arrayName);
    }

    bool ValueFieldWriteBack::emitReplace(ast::ASTNode* target, const Emit& emitChanged, ast::ASTNode* site)
    {
        if (auto* variable = dynamic_cast<ast::VariableNode*>(target))
        {
            const std::string& name = variable->getName();
            if (ctx.variableTracker.resolveLocal(name, frameStart()) == SIZE_MAX && isInstanceFieldOfCurrentClass(name))
            {
                // A bare field name is `this.name`.
                const size_t thisSlot = ctx.variableTracker.resolveLocal("this", frameStart());
                ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(thisSlot), site);
                ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, site);
                emitGetField(name, site, ctx.currentClassNode->getClassName());
                emitChanged();
                emitSetField(name, site, ctx.currentClassNode->getClassName());
                return true;
            }
            variable->accept(ctx.visitor);
            emitChanged();
            emitStoreBack(name, site, true);
            return true;
        }
        if (auto* member = dynamic_cast<ast::MemberAccessNode*>(target))
        {
            const std::string field = member->getMemberName();
            const std::string holderType = FieldAccessEmitter(ctx).receiverType(member->getObject());
            const Emit changeField = [&] {
                ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, site);
                emitGetField(field, site, holderType);
                emitChanged();
                emitSetField(field, site, holderType);
            };
            if (isValueObject(member->getObject()))
            {
                // The object holding the field is a value object too: its
                // changed copy goes back where it came from.
                return emitReplace(member->getObject(), changeField, site);
            }
            member->getObject()->accept(ctx.visitor);
            changeField();
            return true;
        }
        // An array store leaves nothing.
        emitReplaceElement(dynamic_cast<ast::IndexAccessNode*>(target), emitChanged, site);
        return false;
    }
}
