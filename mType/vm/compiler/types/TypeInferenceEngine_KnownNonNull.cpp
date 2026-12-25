#include "TypeInferenceEngine.hpp"
#include <algorithm>
#include "NullConditionFacts.hpp"
#include "NullableSpelling.hpp"
#include "../../../ast/GenericTypeParameter.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../ast/nodes/expressions/ArrayCreationNode.hpp"
#include "../../../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../ast/nodes/expressions/CastExpression.hpp"
#include "../../../ast/nodes/expressions/FloatNode.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/StringNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::types
{
    namespace
    {
        // Values made here: a literal, an object, an array, a lambda, a result
        // of an operator.
        bool isMadeHere(ast::ASTNode* node)
        {
            return dynamic_cast<ast::IntegerNode*>(node) || dynamic_cast<ast::FloatNode*>(node) ||
                   dynamic_cast<ast::StringNode*>(node) || dynamic_cast<ast::BoolNode*>(node) ||
                   dynamic_cast<ast::NewNode*>(node) || dynamic_cast<ast::LambdaNode*>(node) ||
                   dynamic_cast<ast::ArrayLiteralNode*>(node) || dynamic_cast<ast::ArrayCreationNode*>(node) ||
                   dynamic_cast<ast::BinaryOpNode*>(node) || dynamic_cast<ast::UnaryOpNode*>(node);
        }

        // Values whose declared type tells whether they can be null.
        bool isDeclared(ast::ASTNode* node)
        {
            return dynamic_cast<ast::VariableNode*>(node) || dynamic_cast<ast::MemberAccessNode*>(node) ||
                   dynamic_cast<ast::SuperMemberAccessNode*>(node) || dynamic_cast<ast::FunctionCallNode*>(node) ||
                   ast::nodes::classes::methodCallOf(node);
        }
    }

    bool TypeInferenceEngine::isKnownNonNull(ast::ASTNode* node) const
    {
        if (!node || isMadeHere(node))
        {
            return node != nullptr;
        }
        if (auto* cast = dynamic_cast<ast::CastExpression*>(node))
        {
            return !inferCastNullable(cast) && isKnownNonNull(cast->getExpression());
        }
        if (auto* conditional = dynamic_cast<ast::nodes::expressions::TernaryExpNode*>(node))
        {
            const NullConditionFacts facts = analyzeNullCondition(conditional->getCondition());
            const auto isKnown = [this](ast::ASTNode* branch, const std::vector<std::string>& nonNull) {
                const ScopedNullNarrowing narrowing(*nullNarrowingTracker, nonNull);
                return isKnownNonNull(branch);
            };
            return nullNarrowingTracker && isKnown(conditional->getTrueExpression(), facts.whenTrueNonNull) &&
                   isKnown(conditional->getFalseExpression(), facts.whenFalseNonNull);
        }
        return isDeclared(node) && !inferExpressionNullable(node) && isDeclaredNonNull(node);
    }

    // The declared type is known and is no type parameter.
    bool TypeInferenceEngine::isDeclaredNonNull(ast::ASTNode* node) const
    {
        const value::ValueType type = inferExpressionType(node);
        if (type != value::ValueType::OBJECT && type != value::ValueType::ARRAY)
        {
            return type != value::ValueType::VOID;
        }
        if (dynamic_cast<ast::VariableNode*>(node))
        {
            return !inferExpressionClassName(node).empty();
        }
        const auto member = declaredMemberOf(node);
        if (!member || member->type.empty())
        {
            return false;
        }
        const std::string base = ::types::TypeConversionUtils::extractBaseTypeName(member->type);
        const auto names = [&](const auto& parameters) {
            return std::any_of(parameters.begin(), parameters.end(),
                               [&](const auto& parameter) { return parameter.name == base; });
        };
        const auto owner = environment->findClass(::types::TypeConversionUtils::extractBaseTypeName(member->ownerType));
        const auto& own = member->typeParameters;
        return std::find(own.begin(), own.end(), base) == own.end() && !(owner && names(owner->getGenericParameters()));
    }

    std::optional<TypeInferenceEngine::DeclaredMember> TypeInferenceEngine::declaredMemberOf(ast::ASTNode* node) const
    {
        if (auto* call = dynamic_cast<ast::FunctionCallNode*>(node); call && !callOnThis(call))
        {
            const auto* function = findCallMetadata(call);
            return function && !function->isNative
                ? std::make_optional(DeclaredMember{function->returnType, "", function->genericTypeParameters})
                : std::nullopt;
        }
        auto* functionCall = dynamic_cast<ast::FunctionCallNode*>(node);
        if (auto* method = functionCall ? callOnThis(functionCall) : ast::nodes::classes::methodCallOf(node))
        {
            const std::string receiver = resolveMethodCallReceiverClassName(method);
            return receiver.empty() ? std::nullopt : calledMethod(method, receiver);
        }
        auto* access = dynamic_cast<ast::MemberAccessNode*>(node);
        const std::string object = access && access->getObject() ? inferExpressionClassName(access->getObject()) : "";
        const auto classDef = object.empty() ? nullptr : environment->findClass(
            ::types::TypeConversionUtils::extractBaseTypeName(::types::TypeConversionUtils::stripNullable(object)));
        const auto owner = classDef ? classDef->getFieldOwnerInHierarchy(access->getMemberName(), classDef) : nullptr;
        const auto field = owner ? owner->getField(access->getMemberName()) : nullptr;
        return field && field->getUnifiedType()
            ? std::make_optional(DeclaredMember{field->getUnifiedType()->toString(), owner->getName(), {}})
            : std::nullopt;
    }
}
