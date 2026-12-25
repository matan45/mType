#include "ValueFieldWriteBack.hpp"
#include "ArrayOperand.hpp"
#include "ElementRead.hpp"
#include "FieldAccessEmitter.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include "CompilerContext.hpp"
#include "IntOperand.hpp"
#include "TemporaryLocal.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../overload/StaticMemberOwner.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

// MYT-747: the place a value object lives in, evaluated once, read, and given
// the changed value object.
namespace vm::compiler::visitors
{
    using bytecode::OpCode;

    namespace
    {
        errors::TypeException finalVariableError(const std::string& name, ast::ASTNode* site)
        {
            return errors::TypeException("Cannot modify a field of final variable '" + name +
                                         "': changing a field replaces its value object", site->getLocation());
        }
    }

    struct ValueFieldWriteBack::ElementSlots
    {
        TemporaryLocal array;
        TemporaryLocal index;
        TemporaryLocal changed;
        bool onStack = false;  // array and index are on the stack too, for the read

        ElementSlots(CompilerContext& ctx, ast::ASTNode* site)
            : array(ctx, "$place_array", site), index(ctx, "$place_index", site), changed(ctx, "$place_element", site)
        {
        }
    };

    ValueFieldWriteBack::ValueFieldWriteBack(CompilerContext& context)
        : ctx(context)
    {
    }

    ValueFieldWriteBack::~ValueFieldWriteBack() = default;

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
        if (dynamic_cast<ast::SuperMemberAccessNode*>(target))
        {
            return true;
        }
        // An element of something known to be an array (ARRAY_SET stores it).
        auto* element = dynamic_cast<ast::IndexAccessNode*>(target);
        return element && ::types::TypeConversionUtils::hasArraySuffix(typeNameOf(element->getCollection()));
    }

    void ValueFieldWriteBack::emitBase(ast::ASTNode* target, ast::ASTNode* site)
    {
        if (auto* member = dynamic_cast<ast::MemberAccessNode*>(target))
        {
            if (isValueObject(member->getObject()))
            {
                emitBase(member->getObject(), site);
                return;
            }
            member->getObject()->accept(ctx.visitor);
        }
        else if (auto* element = dynamic_cast<ast::IndexAccessNode*>(target))
        {
            elementSlots = std::make_unique<ElementSlots>(ctx, site);
            ArrayOperand::compile(ctx, element->getCollection());
            elementSlots->array.store();
            IntOperand::compile(ctx, element->getIndex(), "Array index");
            elementSlots->index.store();
            elementSlots->onStack = !readsLate;
            if (readsLate)
            {
                ctx.emitter.emitWithLocation(OpCode::POP, site);
                ctx.emitter.emitWithLocation(OpCode::POP, site);
            }
        }
        else if (isBareField(target))
        {
            const size_t thisSlot = ctx.variableTracker.resolveLocal("this", frameStart());
            ctx.emitter.emitWithLocation(OpCode::LOAD_LOCAL, static_cast<uint64_t>(thisSlot), site);
        }
    }

    void ValueFieldWriteBack::emitRead(ast::ASTNode* target, ast::ASTNode* site)
    {
        if (auto* member = dynamic_cast<ast::MemberAccessNode*>(target))
        {
            if (isValueObject(member->getObject()))
            {
                emitRead(member->getObject(), site);
            }
            ctx.emitter.emitWithLocation(OpCode::DUP, site);
            emitGetField(member->getMemberName(), site, FieldAccessEmitter(ctx).receiverType(member->getObject()));
        }
        else if (auto* element = dynamic_cast<ast::IndexAccessNode*>(target))
        {
            if (!elementSlots->onStack)
            {
                elementSlots->array.load();
                elementSlots->index.load();
            }
            elementSlots->onStack = false;
            ElementRead::emit(ctx, element, site);
        }
        else if (isBareField(target))
        {
            ctx.emitter.emitWithLocation(OpCode::DUP, site);
            emitGetField(static_cast<ast::VariableNode*>(target)->getName(), site,
                         ctx.currentClassNode->getClassName());
        }
        else
        {
            target->accept(ctx.visitor);  // a variable, `super.f`
        }
    }

    void ValueFieldWriteBack::emitCurrentValue(ast::ASTNode* receiver, ast::ASTNode* site)
    {
        auto* member = dynamic_cast<ast::MemberAccessNode*>(receiver);
        if (!member || !isValueObject(member->getObject()))
        {
            emitRead(receiver, site);
            return;
        }
        emitCurrentValue(member->getObject(), site);
        emitGetField(member->getMemberName(), site, FieldAccessEmitter(ctx).receiverType(member->getObject()));
    }

    bool ValueFieldWriteBack::emitStore(ast::ASTNode* target, ast::ASTNode* site, bool keep)
    {
        if (auto* member = dynamic_cast<ast::MemberAccessNode*>(target))
        {
            // The changed copy goes into its object's field; a value object
            // with that field is a changed copy then as well.
            emitSetField(member->getMemberName(), site, FieldAccessEmitter(ctx).receiverType(member->getObject()));
            return !isValueObject(member->getObject()) || emitStore(member->getObject(), site, keep);
        }
        if (dynamic_cast<ast::IndexAccessNode*>(target))
        {
            elementSlots->changed.keep();
            elementSlots->array.load();
            elementSlots->index.load();
            elementSlots->changed.load();
            ctx.emitter.emitWithLocation(OpCode::ARRAY_SET, site);  // consumes all three
            if (keep)
            {
                elementSlots->changed.load();
            }
            elementSlots.reset();
            return keep;
        }
        if (auto* field = dynamic_cast<ast::SuperMemberAccessNode*>(target))
        {
            emitSuperStore(field->getMemberName(), site, keep);
            return keep;
        }
        const std::string& name = static_cast<ast::VariableNode*>(target)->getName();
        if (isBareField(target))
        {
            emitSetField(name, site, ctx.currentClassNode->getClassName());
            return true;
        }
        return emitVariableStore(name, site, keep);
    }

    // A local or a global store leaves the copy; a static store consumes it,
    // so with `keep` it is duplicated first.
    bool ValueFieldWriteBack::emitVariableStore(const std::string& name, ast::ASTNode* site, bool keep)
    {
        const std::string staticName = name.find("::") != std::string::npos
            ? overload::StaticMemberOwner::qualifiedStaticField(*ctx.env, name) : staticFieldOfCurrentClass(name);
        const size_t localSlot = ctx.variableTracker.resolveLocal(name, frameStart());
        auto& constants = ctx.program.getConstantPool();
        if (localSlot != SIZE_MAX)
        {
            if (ctx.variableTracker.isLocalFinal(name, frameStart()))
            {
                throw finalVariableError(name, site);
            }
            // MYT-215: the store changes the variable.
            ctx.variableTracker.markVariableAsMutated(localSlot + frameStart());
            ctx.emitter.emitWithLocation(OpCode::STORE_LOCAL, static_cast<uint64_t>(localSlot),
                                         static_cast<uint64_t>(constants.addString(name)), site);
            return true;
        }
        if (!staticName.empty())
        {
            if (keep)
            {
                ctx.emitter.emitWithLocation(OpCode::DUP, site);
            }
            ctx.emitter.emitWithLocation(OpCode::SET_STATIC,
                                         static_cast<uint64_t>(constants.addString(staticName)), site);
            return keep;
        }
        if (ctx.globalRegistry.isFinal(name))
        {
            throw finalVariableError(name, site);
        }
        ctx.emitter.emitWithLocation(OpCode::STORE_VAR, static_cast<uint64_t>(constants.addString(name)), site);
        return true;
    }

    void ValueFieldWriteBack::emitSuperStore(const std::string& field, ast::ASTNode* site, bool keep)
    {
        if (keep)
        {
            ctx.emitter.emitWithLocation(OpCode::DUP, site);
        }
        auto& constants = ctx.program.getConstantPool();
        const uint64_t classIndex = constants.addString(ctx.currentClassNode->getClassName());
        ctx.emitter.emitWithLocation(OpCode::SUPER_SET_FIELD, classIndex,
                                     static_cast<uint64_t>(constants.addString(field)), site);
    }

    void ValueFieldWriteBack::releaseBase()
    {
        elementSlots.reset();
    }

    size_t ValueFieldWriteBack::readDepth(ast::ASTNode* target) const
    {
        return 1 + pathInValue(target).size();
    }

    bool ValueFieldWriteBack::hasBaseObject(ast::ASTNode* target) const
    {
        if (auto* member = dynamic_cast<ast::MemberAccessNode*>(target))
        {
            return !isValueObject(member->getObject()) || hasBaseObject(member->getObject());
        }
        return isBareField(target);
    }

    std::vector<std::string> ValueFieldWriteBack::pathInValue(ast::ASTNode* target) const
    {
        auto* member = dynamic_cast<ast::MemberAccessNode*>(target);
        if (!member || !isValueObject(member->getObject()))
        {
            return {};
        }
        auto path = pathInValue(member->getObject());
        path.push_back(member->getMemberName());
        return path;
    }

    bool ValueFieldWriteBack::isBareField(ast::ASTNode* target) const
    {
        auto* variable = dynamic_cast<ast::VariableNode*>(target);
        return variable && ctx.variableTracker.resolveLocal(variable->getName(), frameStart()) == SIZE_MAX &&
               isInstanceFieldOfCurrentClass(variable->getName());
    }
}
