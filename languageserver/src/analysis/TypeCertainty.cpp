#include "TypeCertainty.hpp"

#include "CompletionScope.hpp"
#include "ReceiverTypeResolver.hpp"
#include "TypeHierarchy.hpp"

#include "../../../mType/ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../../mType/ast/nodes/classes/NewNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../mType/ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../mType/ast/nodes/expressions/BoolNode.hpp"
#include "../../../mType/ast/nodes/expressions/CastExpression.hpp"
#include "../../../mType/ast/nodes/expressions/FloatNode.hpp"
#include "../../../mType/ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../mType/ast/nodes/expressions/IntegerNode.hpp"
#include "../../../mType/ast/nodes/expressions/NullNode.hpp"
#include "../../../mType/ast/nodes/expressions/StringNode.hpp"
#include "../../../mType/ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../mType/ast/nodes/expressions/VariableNode.hpp"
#include "../../../mType/environment/registry/MethodDefinition.hpp"

namespace mtype::lsp::analysis
{
    namespace nodes = ast::nodes::expressions;
    namespace classes = ast::nodes::classes;

    namespace
    {
        template <typename... Nodes>
        bool isOneOf(const ast::ASTNode* node)
        {
            return (dynamic_cast<const Nodes*>(node) || ...);
        }
    }

    TypeCertainty::TypeCertainty(const TypeHierarchy& hierarchy, const ReceiverTypeResolver& resolver,
                                 const CompletionScope& scope)
        : hierarchy_(hierarchy), resolver_(resolver), scope_(scope)
    {
    }

    bool TypeCertainty::isCertain(const ast::ASTNode* expression) const
    {
        // Uncertain until judged: an undeclared `x = x + 1` is its own initializer.
        const auto [known, isNew] = known_.emplace(expression, false);
        if (!isNew) return known->second;
        const bool certain = judge(expression);
        known_[expression] = certain;
        return certain;
    }

    bool TypeCertainty::judge(const ast::ASTNode* expression) const
    {
        if (auto* variable = dynamic_cast<const nodes::VariableNode*>(expression)) {
            const auto* binding = scope_.find(variable->getName());
            return !binding || !binding->initializer || isCertain(binding->initializer);
        }
        if (auto* access = dynamic_cast<const classes::MemberAccessNode*>(expression)) {
            return access->getIsStaticAccess() || isCertain(access->getObject());
        }
        if (auto* element = dynamic_cast<const nodes::IndexAccessNode*>(expression)) {
            return isCertain(element->getCollection());
        }
        if (auto* call = dynamic_cast<const classes::MethodCallNode*>(expression)) {
            return !call->getIsStaticCall() && isCertain(call->getObject())
                && meansOneMethod(resolver_.resolveTypeName(call->getObject(), call->getMethodName()),
                                  call->getMethodName());
        }
        if (auto* operation = dynamic_cast<const nodes::BinaryExpNode*>(expression)) {
            return isCertain(operation->getLeft()) && isCertain(operation->getRight());
        }
        if (auto* operation = dynamic_cast<const nodes::UnaryExpNode*>(expression)) {
            return isCertain(operation->getOperand());
        }
        return isOneOf<nodes::IntegerNode, nodes::FloatNode, nodes::BoolNode, nodes::StringNode, nodes::NullNode,
                       nodes::CastExpression, classes::NewNode, classes::SuperMemberAccessNode>(expression);
    }

    // The resolver picks an overload by its number of arguments alone when it
    // does not know their types, and does not infer the type arguments of a
    // generic method.
    bool TypeCertainty::meansOneMethod(const std::string& type, const std::string& method) const
    {
        const auto hits = hierarchy_.methodsNamed(type, method, MemberScope::Instance);
        return hits.size() == 1 && hits.front().method && hits.front().method->getGenericTypeParameters().empty();
    }
}
