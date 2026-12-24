#include "CompletionReceiver.hpp"

#include "CompletionParse.hpp"
#include "ReceiverTypeResolver.hpp"
#include "TypeHierarchy.hpp"
#include "TypeNames.hpp"

#include "../../../mType/ast/ASTNode.hpp"
#include "../../../mType/ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../mType/ast/nodes/expressions/VariableNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionCallNode.hpp"

namespace mtype::lsp::analysis
{
    namespace
    {
        // `Cls::P` (or `Cls::crP`): the identifier left of the `::` that
        // precedes the placeholder, as the line-text path reads it
        // (internal::identifierBeforeOperator). nullopt without such a `::`.
        std::optional<CompletionReceiver> staticReceiverOf(const std::string& name)
        {
            const std::size_t placeholder = name.find(kCompletionPlaceholder);
            if (placeholder == std::string::npos || placeholder < 2) return std::nullopt;
            const std::size_t sep = name.rfind("::", placeholder - 2);
            if (sep == std::string::npos || sep == 0) return std::nullopt;
            const std::size_t previous = name.rfind("::", sep - 1);
            const std::size_t start = previous == std::string::npos ? 0 : previous + 2;

            CompletionReceiver receiver;
            receiver.kind = CompletionReceiver::Kind::StaticClass;
            receiver.className = name.substr(start, sep - start);
            receiver.isStatic = true;
            return receiver;
        }

        CompletionReceiver expressionReceiver(const ast::ASTNode* object, bool isStatic)
        {
            CompletionReceiver receiver;
            receiver.expression = object;
            receiver.isStatic = isStatic;
            return receiver;
        }
    }

    std::optional<CompletionReceiver> completionReceiverOf(const ast::ASTNode* placeholder)
    {
        namespace classes = ast::nodes::classes;
        if (auto* n = dynamic_cast<const classes::MemberAccessNode*>(placeholder)) {
            if (!n->getObject()) return std::nullopt;
            return expressionReceiver(n->getObject(), n->getIsStaticAccess());
        }
        if (auto* n = dynamic_cast<const classes::MethodCallNode*>(placeholder)) {
            if (!n->getObject()) return std::nullopt;
            return expressionReceiver(n->getObject(), n->getIsStaticCall());
        }
        if (dynamic_cast<const classes::SuperMemberAccessNode*>(placeholder)
            || dynamic_cast<const classes::SuperMethodCallNode*>(placeholder)) {
            CompletionReceiver receiver;
            receiver.kind = CompletionReceiver::Kind::Super;
            return receiver;
        }
        if (auto* n = dynamic_cast<const ast::nodes::expressions::VariableNode*>(placeholder)) {
            return staticReceiverOf(n->getName());
        }
        if (auto* n = dynamic_cast<const ast::nodes::functions::FunctionCallNode*>(placeholder)) {
            return staticReceiverOf(n->getFunctionName());
        }
        return std::nullopt;
    }

    std::vector<std::string> receiverTypeNames(const CompletionReceiver& receiver,
                                               const ReceiverTypeResolver& resolver)
    {
        switch (receiver.kind) {
        case CompletionReceiver::Kind::StaticClass:
            return {TypeHierarchy::baseName(receiver.className)};
        case CompletionReceiver::Kind::Super:
            return {typeNameOf(resolver.lookupVariableType("super"))};
        case CompletionReceiver::Kind::Expression:
            return resolver.memberTypeNames(resolver.resolve(receiver.expression));
        }
        return {};
    }
}
