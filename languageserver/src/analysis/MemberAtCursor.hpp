#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace ast { class ASTNode; }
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
        bool isField = false;    // `obj.f` — a read, not a call
        bool fromSuper = false;  // `super.m()`: never falls back to a same-named free symbol
    };

    // Tries, at the LSP (0-based) cursor on `word`:
    //   `obj.m(...)`  (MethodCallNode),
    //   `obj.f`       (MemberAccessNode),
    //   `super.m(...)` (SuperMethodCallNode).
    // nullopt when no such node is under the cursor, or when a call/access
    // receiver can't be typed (callers keep their text fallbacks). `super`
    // always yields a target so callers can refuse to fall through.
    std::optional<MemberTarget> memberAtCursor(
        const std::shared_ptr<environment::Environment>& environment,
        const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
        int line, int col,
        const std::string& word);

    // The class/interface declaring the target as seen from its receiver
    // (fields first for a field read); "" when nothing matches.
    std::string declaringOwner(const TypeHierarchy& hierarchy, const MemberTarget& target);
}
