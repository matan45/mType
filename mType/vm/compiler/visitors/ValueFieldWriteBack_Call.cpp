#include "ValueFieldWriteBack.hpp"
#include <algorithm>
#include <optional>
#include <string>
#include "CompilerContext.hpp"
#include "TemporaryLocal.hpp"
#include "../analysis/EffectScan.hpp"
#include "../analysis/ValueThisMutation.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAccessNode.hpp"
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
        if (auto* field = dynamic_cast<ast::SuperMemberAccessNode*>(target))
        {
            const auto current = ctx.currentClassNode ? ctx.env->findClass(ctx.currentClassNode->getClassName()) : nullptr;
            const auto parent = current ? current->getParentClass() : nullptr;
            const auto definition = parent ? parent->getFieldInHierarchy(field->getMemberName()) : nullptr;
            return definition && definition->isFinal() ? "final field '" + field->getMemberName() + "'" : "";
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
        if (isFinalField(nullptr, name))
        {
            return "final field '" + name + "'";
        }
        const bool isField = isInstanceFieldOfCurrentClass(name) || staticFieldNodeOfCurrentClass(name);
        return !isField && ctx.globalRegistry.isFinal(name) ? "final variable '" + name + "'" : "";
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
            className = fieldOwnerType(owner);
            className = className.substr(0, className.find('<'));
        }
        auto classDef = className.empty() ? nullptr : ctx.env->findClass(className);
        auto fieldDef = classDef ? classDef->getFieldInHierarchy(fieldName) : nullptr;
        return fieldDef && fieldDef->isFinal();
    }

    bool ValueFieldWriteBack::mayChangeState(ast::ASTNode* expression) const
    {
        const auto valueClassOfType = [this](const std::string& typeName) {
            return ctx.env->findClass(valueClassNamed(ctx, typeName));
        };
        return analysis::EffectScan(ctx.typeInference, valueClassOfType).mayChangeState(expression);
    }

    bool ValueFieldWriteBack::argumentsMayChange(ast::MethodCallNode* call) const
    {
        const auto& arguments = call->getArguments();
        if (std::none_of(arguments.begin(), arguments.end(),
                         [this](const auto& argument) { return mayChangeState(argument.get()); }))
        {
            return false;
        }
        // Other code does not reach a local that no lambda uses: only a store
        // in the arguments changes it.
        ast::ASTNode* root = call->getObject();
        while (auto* member = dynamic_cast<ast::MemberAccessNode*>(root))
        {
            if (!isValueObject(member->getObject())) return true;
            root = member->getObject();
        }
        auto* variable = dynamic_cast<ast::VariableNode*>(root);
        const auto* local = variable ? ctx.variableTracker.findVisibleLocal(variable->getName(), frameStart()) : nullptr;
        if (!local || isUsedByNestedCallable(local->name))
        {
            return true;
        }
        const std::string valueClass = valueClassOf(root);
        return std::any_of(arguments.begin(), arguments.end(), [&](const auto& argument) {
            return analysis::EffectScan::mayStoreTo(argument.get(), local->name, valueClass, *ctx.env);
        });
    }

    bool ValueFieldWriteBack::isUsedByNestedCallable(const std::string& name) const
    {
        if (!ctx.namesInNestedCallables)
        {
            ctx.namesInNestedCallables = analysis::NestedReferenceCollector::collect(ctx.enclosingBodyRoot);
        }
        return ctx.namesInNestedCallables->pessimistic || ctx.namesInNestedCallables->names.contains(name);
    }

    bool ValueFieldWriteBack::readsReceiverLate(ast::MethodCallNode* call) const
    {
        return isValueObject(call->getObject()) && storable(call->getObject()) && argumentsMayChange(call);
    }

    void ValueFieldWriteBack::emitCall(ast::MethodCallNode* call, const Emit& compileCall)
    {
        // A result somebody reads waits in a compiler temporary while the
        // receiver is stored back.
        std::optional<TemporaryLocal> result;
        if (ctx.currentStatement != call)
        {
            result.emplace(ctx, "$call_result", call);
        }
        ast::ASTNode* target = call->getObject();
        readsLate = argumentsMayChange(call);
        emitBase(target, call);
        // value object -> instance; one copy is the call's receiver, the
        // other is turned back into a value object after the call.
        const CallReceiver receiver{call, [&] {
            emitRead(target, call);
            ctx.emitter.emitWithLocation(bytecode::OpCode::VALUE_TO_OBJECT, call);
            ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, call);
        }, readDepth(target) + 1, readsLate};
        ctx.callReceiver = &receiver;
        compileCall();
        if (result)
        {
            result->store();
        }
        ctx.emitter.emitWithLocation(bytecode::OpCode::POP, call);
        ctx.emitter.emitWithLocation(bytecode::OpCode::OBJECT_TO_VALUE, call);
        // A call statement leaves one value: what the store keeps stands in
        // for the result.
        const bool left = emitStore(target, call, !result);
        if (!result)
        {
            return;
        }
        if (left)
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, call);
        }
        result->load();
    }

    void ValueFieldWriteBack::emitCallOnLateReceiver(ast::MethodCallNode* call, const Emit& compileCall)
    {
        ast::ASTNode* target = call->getObject();
        std::optional<TemporaryLocal> result;
        if (hasBaseObject(target))
        {
            result.emplace(ctx, "$call_result", call);
        }
        readsLate = true;
        emitBase(target, call);
        const CallReceiver receiver{call, [&] { emitCurrentValue(target, call); }, 1, true};
        ctx.callReceiver = &receiver;
        compileCall();
        releaseBase();
        if (result)
        {
            // The object the receiver was reached through is below the result.
            result->keep();
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, call);
            result->load();
        }
    }
}