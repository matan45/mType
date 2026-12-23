#include "FieldAccessEmitter.hpp"
#include <cstdint>
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    using ::types::TypeConversionUtils;

    FieldAccessEmitter::FieldAccessEmitter(CompilerContext& context)
        : ctx(context)
    {
    }

    std::string FieldAccessEmitter::receiverType(ast::ASTNode* receiver) const
    {
        if (const auto* variable = dynamic_cast<const ast::nodes::expressions::VariableNode*>(receiver))
        {
            std::string declared = ctx.variableTracker.getLocalClassNameByName(variable->getName());
            if (declared.empty())
            {
                declared = ctx.globalRegistry.getClassName(variable->getName());
            }
            if (!declared.empty())
            {
                return ctx.resolveGenericType(declared);
            }
        }
        return ctx.typeInference.inferExpressionClassName(receiver);
    }

    std::string FieldAccessEmitter::declaringClass(const std::string& receiverType, const std::string& field) const
    {
        const std::string type = TypeConversionUtils::stripNullable(receiverType);
        if (type.empty() || TypeConversionUtils::hasArraySuffix(type))
        {
            return "";
        }
        const auto receiverClass = ctx.env->findClass(TypeConversionUtils::extractBaseTypeName(type));
        if (!receiverClass)
        {
            return "";
        }
        const auto owner = receiverClass->getFieldOwnerInHierarchy(field, receiverClass);
        return owner ? owner->getName() : "";
    }

    void FieldAccessEmitter::emit(bytecode::OpCode opcode, const std::string& field, const std::string& receiverType,
                                  ast::ASTNode* site) const
    {
        const std::string owner = declaringClass(receiverType, field);
        auto& constants = ctx.program.getConstantPool();
        const uint64_t fieldIndex = constants.addString(field);
        if (owner.empty())
        {
            ctx.emitter.emitWithLocation(opcode, fieldIndex, site);
            return;
        }
        ctx.emitter.emitWithLocation(opcode, fieldIndex, static_cast<uint64_t>(constants.addString(owner)), site);
    }
}
