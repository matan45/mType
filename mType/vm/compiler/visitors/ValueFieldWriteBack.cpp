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
        if (!storable(receiver))
        {
            throw errors::TypeException(
                "Cannot modify a field of a value-class temporary: store it in a variable, change it there "
                "and assign it back",
                site->getLocation());
        }
        const bool keep = ctx.currentStatement != site;
        emitBase(receiver, site);
        if (beforeReceiverIsRead)
        {
            beforeReceiverIsRead();
        }
        emitRead(receiver, site);
        emitFieldValue();
        emitSetField(field, site);
        emitStore(receiver, site, keep);
        if (keep)
        {
            for (const auto& step : pathInValue(receiver))
            {
                emitGetField(step, site);
            }
            emitGetField(field, site);
        }
    }

    void ValueFieldWriteBack::emitValueFirst(ast::ASTNode* receiver, const std::string& field,
                                             const Emit& emitFieldValue, ast::ASTNode* site)
    {
        const TemporaryLocal value(ctx, "$stored_value", site);
        beforeReceiverIsRead = [&] {
            emitFieldValue();
            value.keep();
        };
        readsLate = true;
        emit(receiver, field, [&] { value.load(); }, site);
        beforeReceiverIsRead = nullptr;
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
        if (!readsLate)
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
