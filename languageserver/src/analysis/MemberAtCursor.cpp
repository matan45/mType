#include "MemberAtCursor.hpp"

#include "AstPositionIndex.hpp"
#include "ReceiverTypeResolver.hpp"
#include "TypeHierarchy.hpp"

#include "../../../mType/ast/ASTNode.hpp"
#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMemberAssignmentNode.hpp"
#include "../../../mType/ast/nodes/expressions/VariableNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../mType/ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../mType/environment/Environment.hpp"

#include <algorithm>
#include <cstddef>

namespace mtype::lsp::analysis
{
    namespace
    {
        using token::Token;
        using token::TokenType;

        constexpr std::size_t kNoToken = static_cast<std::size_t>(-1);

        MemberTarget superTarget(const std::shared_ptr<environment::Environment>& environment,
                                 const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
                                 int line, int col, const std::string& word)
        {
            MemberTarget target;
            target.name = word;
            target.fromSuper = true;
            if (const auto* cls = findEnclosingClass(roots, line, col); cls && environment) {
                target.receiverType = TypeHierarchy(*environment).superTypeOf(cls->getClassName());
            }
            return target;
        }

        // MYT-497 — whether the AST anchors `node` at the token `index`.
        bool isAnchoredAt(const ast::ASTNode& node, const std::vector<Token>& tokens, std::size_t index)
        {
            return index < tokens.size() && tokens[index].location.getLine() == node.getLocation().getLine()
                && tokens[index].location.getColumn() == node.getLocation().getColumn();
        }

        bool isAssignOperator(TokenType type)
        {
            switch (type) {
                case TokenType::ASSIGN:
                case TokenType::PLUS_ASSIGN:
                case TokenType::MINUS_ASSIGN:
                case TokenType::MULTIPLY_ASSIGN:
                case TokenType::DIVIDE_ASSIGN:
                case TokenType::MODULO_ASSIGN:
                    return true;
                default:
                    return false;
            }
        }

        // The IDENTIFIER token as long as `name` under the (0-based) cursor, or
        // kNoToken. `name` is the word under the cursor in the same content, so
        // position + length pin the spelling. MYT-756 — looked up once, not for
        // each node with the name.
        std::size_t nameTokenAt(const std::vector<Token>& tokens, int line, int col, const std::string& name)
        {
            const auto at = std::find_if(tokens.begin(), tokens.end(), [&](const Token& tok) {
                if (tok.type != TokenType::IDENTIFIER || tok.length != name.size()) return false;
                const int start = tok.location.getColumn() - 1;
                return tok.location.getLine() - 1 == line
                    && col >= start && col < start + static_cast<int>(tok.length);
            });
            return at != tokens.end() ? static_cast<std::size_t>(at - tokens.begin()) : kNoToken;
        }

        // `.|?. IDENT <op>` around the token `name`; `super.` before it when `afterSuper`.
        bool isWritten(const std::vector<Token>& tokens, std::size_t name, bool afterSuper)
        {
            if (name == kNoToken || name < 1 || name + 1 >= tokens.size()) return false;
            if (!isAssignOperator(tokens[name + 1].type)) return false;
            const TokenType dot = tokens[name - 1].type;
            if (afterSuper) return dot == TokenType::DOT && name >= 2 && tokens[name - 2].type == TokenType::SUPER;
            return dot == TokenType::DOT || dot == TokenType::QUESTION_DOT;
        }

        // A VariableNode anchored at the IDENTIFIER under the cursor. The
        // read synthesized for a compound `x += 1` is anchored at the
        // operator, so it never matches.
        bool findBareNameAt(const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
                            const std::vector<Token>& tokens,
                            int line, int col, const std::string& name)
        {
            const std::size_t at = nameTokenAt(tokens, line, col, name);
            return at != kNoToken && walkAst(roots, [&](const ast::ASTNode* n) -> bool {
                auto* variable = dynamic_cast<const ast::nodes::expressions::VariableNode*>(n);
                return variable && variable->getName() == name && isAnchoredAt(*variable, tokens, at);
            });
        }

        // MYT-497 — a bare field read (`engine` in `engine.start()` inside a
        // method). Instance fields are seen through the enclosing class so
        // its `extends` bindings apply; statics through their declaring class
        // (fieldNamed(Static) covers the receiver class only).
        std::optional<MemberTarget> bareFieldTarget(const ReceiverTypeResolver& resolver,
                                                    const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
                                                    const std::vector<Token>& tokens,
                                                    int line, int col, const std::string& word)
        {
            if (!findBareNameAt(roots, tokens, line, col, word)) return std::nullopt;
            auto hit = resolver.bareFieldHit(word);
            if (!hit) return std::nullopt;
            const auto* cls = findEnclosingClass(roots, line, col);
            if (!cls) return std::nullopt;
            return MemberTarget{hit->isStatic ? hit->owner : cls->getClassName(), word, hit->isStatic, true, false};
        }

        // MYT-718 — a bare call of a method of the enclosing class, own or
        // inherited: `this.word(...)`, or a static one's `Owner::word(...)`.
        std::optional<MemberTarget> bareMethodTarget(const ReceiverTypeResolver& resolver,
                                                     const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
                                                     int line, int col, const std::string& word)
        {
            const auto* call = findFunctionCallAt(roots, line, col, word);
            const auto* cls = call ? findEnclosingClass(roots, line, col) : nullptr;
            if (!cls) return std::nullopt;
            for (const auto& hit : resolver.bareMethodHits(word)) {
                if (hit.params.size() != call->getArgumentCount()) continue;
                return MemberTarget{hit.isStatic ? hit.owner : cls->getClassName(), word, hit.isStatic, false, false};
            }
            return std::nullopt;
        }
    }

    const ast::nodes::statements::MemberAssignmentNode* findMemberAssignmentAt(
        const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
        const std::vector<token::Token>& tokens,
        int line, int col,
        const std::string& memberName)
    {
        const std::size_t at = nameTokenAt(tokens, line, col, memberName);
        if (!isWritten(tokens, at, /*afterSuper*/ false)) return nullptr;
        const ast::nodes::statements::MemberAssignmentNode* match = nullptr;
        walkAst(roots, [&](const ast::ASTNode* n) -> bool {
            auto* write = dynamic_cast<const ast::nodes::statements::MemberAssignmentNode*>(n);
            if (!write || write->getMemberName() != memberName || !isAnchoredAt(*write, tokens, at + 1)) return false;
            match = write;
            return true;
        });
        return match;
    }

    bool findSuperFieldAt(
        const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
        const std::vector<token::Token>& tokens,
        int line, int col,
        const std::string& memberName)
    {
        const std::size_t at = nameTokenAt(tokens, line, col, memberName);
        if (at == kNoToken || at < 2) return false;
        if (tokens[at - 2].type != TokenType::SUPER || tokens[at - 1].type != TokenType::DOT) return false;
        const bool written = isWritten(tokens, at, /*afterSuper*/ true);
        return walkAst(roots, [&](const ast::ASTNode* n) -> bool {
            if (auto* read = dynamic_cast<const ast::nodes::classes::SuperMemberAccessNode*>(n)) {
                return read->getMemberName() == memberName && isAnchoredAt(*read, tokens, at - 2);
            }
            auto* write = dynamic_cast<const ast::nodes::classes::SuperMemberAssignmentNode*>(n);
            return write && written && write->getMemberName() == memberName && isAnchoredAt(*write, tokens, at + 1);
        });
    }

    std::optional<MemberTarget> memberAtCursor(
        const std::shared_ptr<environment::Environment>& environment,
        const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
        const std::vector<token::Token>& tokens,
        int line, int col,
        const std::string& word)
    {
        if (word.empty()) return std::nullopt;
        const ReceiverTypeResolver resolver(environment, &roots, line, col);

        if (const auto* call = findMethodCallAt(roots, line, col, word)) {
            std::string type = resolver.resolveTypeName(call->getObject(), word);
            if (type.empty()) return std::nullopt;
            return MemberTarget{std::move(type), word, call->getIsStaticCall(), false, false};
        }
        if (const auto* access = findMemberAccessAt(roots, line, col, word)) {
            std::string type = resolver.resolveTypeName(access->getObject(), word);
            if (type.empty()) return std::nullopt;
            return MemberTarget{std::move(type), word, access->getIsStaticAccess(), true, false};
        }
        if (const auto* write = findMemberAssignmentAt(roots, tokens, line, col, word)) {
            std::string type = resolver.resolveTypeName(write->getObject(), word);
            if (type.empty()) return std::nullopt;
            return MemberTarget{std::move(type), word, false, true, false};
        }
        if (findSuperMethodCallAt(roots, line, col, word)) {
            return superTarget(environment, roots, line, col, word);
        }
        if (findSuperFieldAt(roots, tokens, line, col, word)) {
            MemberTarget target = superTarget(environment, roots, line, col, word);
            target.isField = true;
            return target;
        }
        if (auto target = bareMethodTarget(resolver, roots, line, col, word)) return target;
        return bareFieldTarget(resolver, roots, tokens, line, col, word);
    }

    std::string declaringOwner(const TypeHierarchy& hierarchy, const MemberTarget& target)
    {
        if (target.receiverType.empty()) return {};
        if (target.isField) {
            const auto first = target.isStatic ? MemberScope::Static : MemberScope::Instance;
            const auto second = target.isStatic ? MemberScope::Instance : MemberScope::Static;
            for (const auto scope : {first, second}) {
                if (auto field = hierarchy.fieldNamed(target.receiverType, target.name, scope)) {
                    return field->owner;
                }
            }
        }
        return hierarchy.declaringTypeOf(target.receiverType, target.name);
    }
}
