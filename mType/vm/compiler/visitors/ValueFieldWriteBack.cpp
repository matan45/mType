#include "ValueFieldWriteBack.hpp"
#include "FieldAccessEmitter.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include "CompilerContext.hpp"
#include "GenericScopeHelper.hpp"
#include "TemporaryLocal.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../overload/StaticMemberOwner.hpp"
#include "../../../ast/GenericType.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        bool isThis(ast::ASTNode* node)
        {
            auto* variable = dynamic_cast<ast::VariableNode*>(node);
            return variable && variable->getName() == "this";
        }

        errors::TypeException finalVariableError(const std::string& name, ast::ASTNode* site)
        {
            return errors::TypeException("Cannot modify a field of final variable '" + name +
                                         "': changing a field replaces its value object", site->getLocation());
        }
    }

    ValueFieldWriteBack::ValueFieldWriteBack(CompilerContext& context)
        : ctx(context)
    {
    }

    bool ValueFieldWriteBack::applies(ast::ASTNode* receiver) const
    {
        return isValueObject(receiver);
    }

    bool ValueFieldWriteBack::isValueObject(ast::ASTNode* node) const
    {
        return !valueClassOf(node).empty();
    }

    std::string ValueFieldWriteBack::valueClassOf(ast::ASTNode* node) const
    {
        if (!node || isThis(node))
        {
            return "";
        }
        std::string className = typeNameOf(node);
        auto* variable = dynamic_cast<ast::VariableNode*>(node);
        if (className.empty() && variable &&
            ctx.variableTracker.resolveLocal(variable->getName(), frameStart()) == SIZE_MAX)
        {
            className = ::types::TypeConversionUtils::stripNullable(staticFieldTypeOfCurrentClass(variable->getName()));
        }
        return valueClassNamed(ctx, className);
    }

    std::string ValueFieldWriteBack::typeNameOf(ast::ASTNode* node) const
    {
        const std::string inferred = ctx.typeInference.inferExpressionClassName(node);
        if (!inferred.empty())
        {
            return ::types::TypeConversionUtils::stripNullable(inferred);
        }
        if (auto* element = dynamic_cast<ast::IndexAccessNode*>(node))
        {
            const std::string array = typeNameOf(element->getCollection());
            if (array.rfind("Array<", 0) == 0 && array.back() == '>')
            {
                return array.substr(6, array.size() - 7);
            }
            return ::types::TypeConversionUtils::hasArraySuffix(array) ? array.substr(0, array.size() - 2) : "";
        }
        auto* member = dynamic_cast<ast::MemberAccessNode*>(node);
        if (!member)
        {
            return "";
        }
        auto field = ctx.typeInference.receiverFieldTypeName(
            fieldOwnerType(member->getObject()), member->getMemberName(), nullptr);
        return field.value_or("");
    }

    std::string ValueFieldWriteBack::fieldOwnerType(ast::ASTNode* object) const
    {
        std::string type = typeNameOf(object);
        while (isTypeParamInScope(ctx, type))
        {
            // The bound that is a class: it declares the fields.
            const auto bounds = typeParamConstraintsInScope(ctx, type);
            const auto isClass = [&](const std::string& bound) {
                return isTypeParamInScope(ctx, bound) ||
                       ctx.env->findClass(::types::TypeConversionUtils::extractBaseTypeName(bound)) != nullptr;
            };
            const auto bound = std::find_if(bounds.begin(), bounds.end(), isClass);
            if (bound == bounds.end() || *bound == type)
            {
                return "";
            }
            type = *bound;
        }
        return type;
    }

    std::string ValueFieldWriteBack::valueClassNamed(const CompilerContext& ctx, const std::string& typeName)
    {
        std::string className = ::types::TypeConversionUtils::stripNullable(typeName);
        if (className.empty() || ::types::TypeConversionUtils::hasArraySuffix(className))
        {
            return "";
        }
        if (isTypeParamInScope(ctx, className))
        {
            for (const auto& bound : typeParamConstraintsInScope(ctx, className))
            {
                const std::string boundClass = bound == className ? "" : valueClassNamed(ctx, bound);
                if (!boundClass.empty()) return boundClass;
            }
            return "";
        }
        className = className.substr(0, className.find('<'));
        auto classDef = ctx.env->findClass(className);
        return classDef && classDef->isValueClass() ? className : "";
    }

    void ValueFieldWriteBack::emit(ast::ASTNode* receiver, const std::string& field, const Emit& emitFieldValue,
                                   ast::ASTNode* site)
    {
        // A final field holding the value object cannot take the changed
        // copy (the interpreter refused the store at run time; the inline
        // cache let it through).
        const std::string blocked = finalTargetOf(receiver);
        if (blocked.rfind("final field", 0) == 0)
        {
            throw errors::TypeException(
                "Cannot modify a field of " + blocked + ": changing a field replaces its value object",
                site->getLocation());
        }
        const bool asStatement = ctx.currentStatement == site;
        const FieldPath path = emitWrite(receiver, field, emitFieldValue, site, !asStatement);
        if (!asStatement)
        {
            for (const auto& step : path)
            {
                emitGetField(step, site);
            }
        }
    }

    void ValueFieldWriteBack::emitValueFirst(ast::ASTNode* receiver, const std::string& field,
                                             const Emit& emitFieldValue, ast::ASTNode* site)
    {
        const TemporaryLocal value(ctx, "$stored_value", site);
        beforeReceiverIsRead = [&] {
            emitFieldValue();
            value.store();
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, site);
        };
        emit(receiver, field, [&] { value.load(); }, site);
        beforeReceiverIsRead = nullptr;
    }

    void ValueFieldWriteBack::emitReceiverOf(ast::ASTNode* receiver, ast::ASTNode* site)
    {
        auto* member = isValueObject(receiver) ? dynamic_cast<ast::MemberAccessNode*>(receiver) : nullptr;
        if (!member)
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, site);
            return;
        }
        emitReceiverOf(member->getObject(), site);
        emitGetField(member->getMemberName(), site, FieldAccessEmitter(ctx).receiverType(member->getObject()));
    }

    ValueFieldWriteBack::FieldPath ValueFieldWriteBack::emitWrite(ast::ASTNode* target, const std::string& field,
                                                                  const Emit& emitFieldValue, ast::ASTNode* site,
                                                                  bool keep)
    {
        if (!isValueObject(target))
        {
            // A reference object or `this`: an ordinary field store, which
            // leaves the field's new value.
            target->accept(ctx.visitor);
            if (beforeReceiverIsRead)
            {
                beforeReceiverIsRead();
            }
            emitFieldValue();
            emitSetField(field, site, FieldAccessEmitter(ctx).receiverType(target));
            return {};
        }
        if (auto* member = dynamic_cast<ast::MemberAccessNode*>(target))
        {
            // The changed copy of `target` goes into its object's field.
            const std::string outer = member->getMemberName();
            FieldPath path = emitWrite(member->getObject(), outer, [&] {
                ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, site);
                emitGetField(outer, site, FieldAccessEmitter(ctx).receiverType(member->getObject()));
                emitFieldValue();
                emitSetField(field, site);
            }, site, keep);
            path.push_back(field);
            return path;
        }
        if (auto* variable = dynamic_cast<ast::VariableNode*>(target))
        {
            return emitVariableWrite(variable, field, emitFieldValue, site, keep);
        }
        if (dynamic_cast<ast::IndexAccessNode*>(target))
        {
            throw errors::TypeException(
                "Cannot modify a field of a value-class field of an array element in place: copy the "
                "element to a variable, change it there and store it back",
                site->getLocation());
        }
        throw errors::TypeException(
            "Cannot modify a field of a value-class temporary: store it in a variable, change it there "
            "and assign it back",
            site->getLocation());
    }

    // Leaves the variable's new value object (or, for a bare field, the
    // field's new value object).
    ValueFieldWriteBack::FieldPath ValueFieldWriteBack::emitVariableWrite(
        ast::VariableNode* variable, const std::string& field, const Emit& emitFieldValue, ast::ASTNode* site,
        bool keep)
    {
        if (beforeReceiverIsRead)
        {
            beforeReceiverIsRead();
        }
        const std::string& name = variable->getName();
        if (ctx.variableTracker.resolveLocal(name, frameStart()) == SIZE_MAX && isInstanceFieldOfCurrentClass(name))
        {
            // A bare field name is `this.name`.
            size_t thisSlot = ctx.variableTracker.resolveLocal("this", frameStart());
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(thisSlot), site);
            ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, site);
            emitGetField(name, site, ctx.currentClassNode->getClassName());
            emitFieldValue();
            emitSetField(field, site);
            emitSetField(name, site, ctx.currentClassNode->getClassName());
            return {field};
        }
        variable->accept(ctx.visitor);
        emitFieldValue();
        emitSetField(field, site);
        emitStoreBack(name, site, keep);
        return {field};
    }

    // Stores the changed copy on top of the stack into variable `name`. A
    // local or a global store leaves the copy; a static store consumes it,
    // so with `keep` it is duplicated first.
    void ValueFieldWriteBack::emitStoreBack(const std::string& name, ast::ASTNode* site, bool keep)
    {
        std::string staticName = name.find("::") != std::string::npos
            ? overload::StaticMemberOwner::qualifiedStaticField(*ctx.env, name) : staticFieldOfCurrentClass(name);
        const size_t localSlot = ctx.variableTracker.resolveLocal(name, frameStart());
        if (localSlot != SIZE_MAX)
        {
            if (ctx.variableTracker.isLocalFinal(name, frameStart()))
            {
                throw finalVariableError(name, site);
            }
            // MYT-215: the store changes the variable.
            ctx.variableTracker.markVariableAsMutated(localSlot + frameStart());
            const size_t nameIndex = ctx.program.getConstantPool().addString(name);
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(localSlot),
                                         static_cast<uint64_t>(nameIndex), site);
            return;
        }
        if (!staticName.empty())
        {
            if (keep)
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, site);
            }
            const size_t nameIndex = ctx.program.getConstantPool().addString(staticName);
            ctx.emitter.emitWithLocation(bytecode::OpCode::SET_STATIC, static_cast<uint64_t>(nameIndex), site);
            return;
        }
        if (ctx.globalRegistry.isFinal(name))
        {
            throw finalVariableError(name, site);
        }
        const size_t nameIndex = ctx.program.getConstantPool().addString(name);
        ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_VAR, static_cast<uint64_t>(nameIndex), site);
    }

    bool ValueFieldWriteBack::isInstanceFieldOfCurrentClass(const std::string& name) const
    {
        if (!ctx.currentClassNode || !ctx.inInstanceMethod)
        {
            return false;
        }
        auto classDef = ctx.env->findClass(ctx.currentClassNode->getClassName());
        auto fieldDef = classDef ? classDef->getField(name) : nullptr;
        return fieldDef && !fieldDef->isStatic();
    }

    std::string ValueFieldWriteBack::staticFieldOfCurrentClass(const std::string& name) const
    {
        return staticFieldNodeOfCurrentClass(name) ? ctx.currentClassNode->getClassName() + "::" + name : "";
    }

    std::string ValueFieldWriteBack::staticFieldTypeOfCurrentClass(const std::string& name) const
    {
        const ast::FieldNode* field = staticFieldNodeOfCurrentClass(name);
        return field && field->getGenericType() ? field->getGenericType()->toString() : "";
    }

    const ast::FieldNode* ValueFieldWriteBack::staticFieldNodeOfCurrentClass(const std::string& name) const
    {
        if (!ctx.currentClassNode)
        {
            return nullptr;
        }
        for (const auto& field : ctx.currentClassNode->getFields())
        {
            auto* fieldNode = dynamic_cast<ast::FieldNode*>(field.get());
            if (fieldNode && fieldNode->getName() == name && fieldNode->getIsStatic())
            {
                return fieldNode;
            }
        }
        return nullptr;
    }

    size_t ValueFieldWriteBack::frameStart() const
    {
        return ctx.functionFrameManager.isInFunction() ? ctx.functionFrameManager.currentFrame().localStartSlot : 0;
    }

    void ValueFieldWriteBack::emitSetField(const std::string& field, ast::ASTNode* site,
                                           const std::string& receiverType)
    {
        FieldAccessEmitter(ctx).emit(bytecode::OpCode::SET_FIELD, field, receiverType, site);
        markNonNullReceiver();
    }

    void ValueFieldWriteBack::markNonNullReceiver() const
    {
        if (!beforeReceiverIsRead)
        {
            ctx.program.setLastInstructionFlags(bytecode::BytecodeProgram::INSTR_FLAG_NONNULL_RECEIVER);
        }
    }

    void ValueFieldWriteBack::emitGetField(const std::string& field, ast::ASTNode* site,
                                           const std::string& receiverType)
    {
        FieldAccessEmitter(ctx).emit(bytecode::OpCode::GET_FIELD, field, receiverType, site);
        markNonNullReceiver();
    }
}
