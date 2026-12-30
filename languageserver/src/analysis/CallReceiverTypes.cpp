#include "CallReceiverTypes.hpp"

#include "AstPositionIndex.hpp"
#include "ReceiverTypeResolver.hpp"
#include "ScopeResolver.hpp"
#include "../DocumentManager.hpp"
#include "../utils/LSPUtils.hpp"

#include "../../../mType/ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../../mType/ast/nodes/expressions/VariableNode.hpp"

#include <cstddef>
#include <functional>
#include <iterator>
#include <utility>
#include <vector>

namespace mtype::lsp::analysis
{
    namespace
    {
        using AstPath = std::vector<const ast::ASTNode*>;
        using ast::nodes::classes::MethodCallNode;

        // An outer node before the ones in it, as ScopeResolver likes it.
        void visitCalls(const ast::ASTNode* node, AstPath& path, const std::function<void(const MethodCallNode&)>& visit)
        {
            path.push_back(node);
            if (const auto* call = dynamic_cast<const MethodCallNode*>(node)) visit(*call);
            forEachChild(node, [&](const ast::ASTNode* child) {
                visitCalls(child, path, visit);
                return false;
            });
            path.pop_back();
        }

        // The name that stands before the `.` of a call; "" for `f().g()`.
        std::string nameOf(const ast::ASTNode* receiver)
        {
            if (const auto* member = dynamic_cast<const ast::nodes::classes::MemberAccessNode*>(receiver)) {
                return member->getMemberName();
            }
            const auto* variable = dynamic_cast<const ast::nodes::expressions::VariableNode*>(receiver);
            if (!variable) return "";
            const std::string& name = variable->getName();  // may be `Class::field`
            const std::size_t scope = name.rfind("::");
            return scope == std::string::npos ? name : name.substr(scope + 2);
        }

        const std::string& nearest(const std::map<int, std::string>& typesByLine, int line)
        {
            const auto after = typesByLine.lower_bound(line);
            if (after == typesByLine.begin()) return after->second;
            const auto before = std::prev(after);
            return after != typesByLine.end() && after->first - line < line - before->first ? after->second
                                                                                            : before->second;
        }
    }

    std::string CallReceiverTypes::typeOf(const std::string& receiver, const std::string& method, int line)
    {
        if (!isRead_) {
            readCalls();
            readTokenPairs();
            isRead_ = true;
        }
        if (const auto call = calls_.find(receiver + "." + method); call != calls_.end()) {
            return nearest(call->second, line);
        }
        const auto pair = tokenPairs_.find(receiver);
        return pair == tokenPairs_.end() ? "" : pair->second;
    }

    void CallReceiverTypes::readCalls()
    {
        if (!doc_.environment) return;
        AstPath path;
        ScopeResolver scopes(doc_.environment);
        const auto add = [&](const MethodCallNode& call) {
            const std::string name = nameOf(call.getObject());
            if (name.empty()) return;
            const ReceiverTypeResolver resolver(doc_.environment, &doc_.ast, 0, 0, &scopes.at(path));
            // The members of a `T` are those of its bound (MYT-533).
            std::string type = resolver.resolveTypeName(call.getObject(), call.getMethodName());
            if (type.empty()) return;
            calls_[name + "." + call.getMethodName()].emplace(call.getLocation().getLine() - 1, std::move(type));
        };
        for (const auto& root : doc_.ast) {
            if (root) visitCalls(root.get(), path, add);
        }
    }

    void CallReceiverTypes::readTokenPairs()
    {
        using token::TokenType;
        const auto& tokens = doc_.tokens;
        for (std::size_t i = 1; i < tokens.size(); ++i) {
            if (tokens[i].type != TokenType::IDENTIFIER || tokens[i - 1].type != TokenType::IDENTIFIER) continue;
            tokenPairs_.try_emplace(utils::tokenText(&doc_, tokens[i]), utils::tokenText(&doc_, tokens[i - 1]));
        }
    }
}
