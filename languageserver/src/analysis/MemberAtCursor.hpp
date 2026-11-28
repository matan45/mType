#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "../../../mType/token/Token.hpp"

namespace ast { class ASTNode; }
namespace ast::nodes::statements { class MemberAssignmentNode; }
namespace environment { class Environment; }

namespace mtype::lsp::analysis
{
    class TypeHierarchy;

    // MYT-496 — the member a hover / go-to-definition cursor names, with the
    // receiver typed through ReceiverTypeResolver.
    struct MemberTarget
    {
        // Full spelling ("Box<Int>", "Foo[]") so the receiver's own generic
        // arguments bind; for `super.m()` the `extends` clause with its
        // arguments, "" when the enclosing class can't be found.
        std::string receiverType;
        std::string name;
        bool isStatic = false;   // `Class::m()`
        bool isField = false;    // `obj.f`, `obj.f = v`, `super.f`, a bare field — not a call
        bool fromSuper = false;  // `super.m()`: never falls back to a same-named free symbol
    };

    // Tries, at the LSP (0-based) cursor on `word`:
    //   `obj.m(...)`    (MethodCallNode),
    //   `obj.f`         (MemberAccessNode),
    //   `obj.f = v`     (MemberAssignmentNode, MYT-497),
    //   `super.m(...)`  (SuperMethodCallNode),
    //   `super.f`       (SuperMemberAccessNode / SuperMemberAssignmentNode, MYT-497),
    //   a bare field read inside a method or constructor (VariableNode, MYT-497).
    // `tokens` are the document's tokens for the same content: writes and
    // `super.f` are anchored away from the member name, so the name is found
    // in them. nullopt when no such node is under the cursor, or when a
    // call/access receiver can't be typed (callers keep their text
    // fallbacks). `super` always yields a target so callers can refuse to
    // fall through.
    std::optional<MemberTarget> memberAtCursor(
        const std::shared_ptr<environment::Environment>& environment,
        const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
        const std::vector<token::Token>& tokens,
        int line, int col,
        const std::string& word);

    // The class/interface declaring the target as seen from its receiver
    // (fields first for a field read); "" when nothing matches.
    std::string declaringOwner(const TypeHierarchy& hierarchy, const MemberTarget& target);

    // MYT-497 — `obj.f = v` / `obj.f += v` / `obj?.f = v` with the 0-based
    // cursor on `f`. MemberAssignmentNode is anchored at the operator and
    // keeps no location for the member name, so the token at the anchor
    // must be the operator, preceded by IDENT(memberName) under the cursor
    // and `.` / `?.`. A stale AST (kept after a failed parse) whose anchors
    // no longer line up with `tokens` never matches.
    const ast::nodes::statements::MemberAssignmentNode* findMemberAssignmentAt(
        const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
        const std::vector<token::Token>& tokens,
        int line, int col,
        const std::string& memberName);

    // MYT-497 — `super.f` (a read, anchored at `super`) or `super.f = v` /
    // `super.f += v` (anchored at the operator) with the cursor on `f`.
    bool findSuperFieldAt(
        const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
        const std::vector<token::Token>& tokens,
        int line, int col,
        const std::string& memberName);
}
