#include "OperandTypes.hpp"

#include "CompletionScope.hpp"
#include "DeclaredTypes.hpp"
#include "OperationTypes.hpp"
#include "TypeNames.hpp"
#include "../DocumentManager.hpp"

#include "../../../mType/ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../mType/ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../mType/ast/nodes/expressions/VariableNode.hpp"
#include "../../../mType/ast/utils/InterfaceShape.hpp"
#include "../../../mType/types/TypeConversionUtils.hpp"

#include <utility>

namespace mtype::lsp::analysis
{
    namespace nodes = ast::nodes::expressions;
    using value::ParameterType;
    using value::ValueType;

    OperandTypes::OperandTypes(const Document& doc, const TypeHierarchy& hierarchy, const Names& importedNames,
                               const CompletionScope& scope)
        : importedNames_(importedNames),
          scope_(scope),
          resolver_(doc.environment, &doc.ast, 0, 0, &scope_),
          choice_(*doc.environment, resolver_),
          certainty_(hierarchy, resolver_, scope_),
          validator_(doc.environment)
    {
        useTypeParameters(validator_, scope_.enclosingCallable, scope_.enclosingClass);
    }

    OperandTypes::Operand OperandTypes::of(const ast::ASTNode* expression)
    {
        const ParameterType type = typeOf(expression);
        const bool isNamed = type.basicType == ValueType::OBJECT || type.basicType == ValueType::ARRAY;
        const Operand operand{type.basicType, isNamed ? type.toString() : ""};
        // A class that is not known proves nothing.
        const auto kind = validator_.operandKinds().of(operand.type, operand.className);
        return kind == vm::compiler::types::OperandKind::Unknown ? Operand{} : operand;
    }

    ParameterType OperandTypes::typeOf(const ast::ASTNode* expression)
    {
        if (const auto known = known_.find(expression); known != known_.end()) return known->second;
        ParameterType type(ValueType::VOID);
        if (certainty_.isCertain(expression)) {
            const bool isOperation = dynamic_cast<const nodes::BinaryExpNode*>(expression) ||
                                     dynamic_cast<const nodes::UnaryExpNode*>(expression);
            const auto found = isOperation
                ? operationType(*expression, [this](const ast::ASTNode* operand) {
                      return std::optional(typeOf(operand));
                  }, validator_.operandKinds())
                : choice_.argumentType(expression);
            if (found) type = named(*found);
        }
        known_.insert_or_assign(expression, type);
        return type;
    }

    void OperandTypes::forget(const ast::ASTNode* operation)
    {
        known_.insert_or_assign(operation, ParameterType(ValueType::VOID));
    }

    bool OperandTypes::isDeclaredNullable(const ast::ASTNode* expression) const
    {
        if (!certainty_.isCertain(expression)) return false;
        if (auto* variable = dynamic_cast<const nodes::VariableNode*>(expression)) {
            const auto* binding = scope_.find(variable->getName());
            if (binding && binding->nullable) return true;
        }
        const auto type = resolver_.resolve(expression);
        return type && type->isNullable();
    }

    bool OperandTypes::isOfTypeParameter(const ast::ASTNode* expression) const
    {
        const std::string name = ::types::TypeConversionUtils::stripNullable(typeNameOf(resolver_.resolve(expression)));
        return typeParameterBounds(name, scope_.enclosingCallable, scope_.enclosingClass).has_value();
    }

    ParameterType OperandTypes::named(ParameterType type) const
    {
        for (auto* name : {&type.className, &type.interfaceName, &type.arrayElementTypeName}) {
            if (*name) *name = nameOf(**name);
        }
        return type;
    }

    std::string OperandTypes::nameOf(const std::string& written) const
    {
        const std::string name =
            importedNames_.empty() ? written : ast::utils::InterfaceShape::spelled(written, importedNames_);
        return validator_.operandKinds().readAs(name);
    }
}
