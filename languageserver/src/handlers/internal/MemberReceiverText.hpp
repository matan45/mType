#pragma once

#include <cstddef>
#include <optional>
#include <string>

namespace mtype::lsp::internal
{
    // Detects the member-access operator (`::` or `.`) at the end of
    // `trimmed`. If the cursor sits mid-identifier just after a member
    // operator (`foo.ba|r`), the typed prefix has eaten the partial token;
    // it is stripped from `trimmed` so the operator can be re-located.
    struct MemberOperatorMatch
    {
        std::string trimmed;
        std::size_t operatorPos;
        bool isStaticAccess;
    };

    std::optional<MemberOperatorMatch> findMemberOperator(
        std::string trimmed, const std::string& typedPrefix);

    // The identifier directly before the operator at `operatorPos` (the
    // receiver of `foo.` / `foo?.` / `Foo::`); "" when something else is.
    std::string identifierBeforeOperator(const std::string& trimmed, std::size_t operatorPos);

    // MYT-496 — the whole receiver expression before a member operator.
    struct MemberReceiver
    {
        std::string identifier;  // as identifierBeforeOperator
        // The receiver chain when it is more than that identifier:
        // `b.get()`, `apples[0]`, `h.apple`, `App::a`, `new Foo()`,
        // `(c ? a : b)`. "" for a bare identifier, a `::` access, or text the
        // backward scan can't delimit (unbalanced brackets).
        std::string chainText;
    };

    // Scans back from `operatorPos` over identifiers, `.` / `?.` / `::`
    // connectors, balanced `(...)` / `[...]` groups (string literals inside
    // skipped), generic arguments before a call (`new Box<Int>()`) and a
    // leading `new`. Static access (`Foo::`) never yields a chain.
    MemberReceiver receiverBeforeOperator(const std::string& trimmed,
                                          std::size_t operatorPos,
                                          bool isStaticAccess);

    // MYT-428 — a member operator (`.`, `?.`, `::`) before the identifier the
    // caret sits after, looking back across whitespace AND line breaks
    // (`b\n    .get()\n    .|`, `h.\n    |`), so whether the request is a
    // member completion isn't decided by the caret's line alone. The caret's
    // CompletionParse then confirms it and delimits the receiver.
    struct OperatorBeforeCaret
    {
        bool isStaticAccess = false;  // `::`
        // The receiver's text ends in an identifier character (`d.`, `this.`,
        // `h.apple.`) rather than `)`, `]` or a quote. An untypable receiver
        // then completes to an empty list, any other to the general list —
        // the line-text rule (an identifier right before the operator).
        bool receiverEndsInIdentifier = false;
    };

    // `caret` is a byte offset into `content` (analysis::caretOffset).
    std::optional<OperatorBeforeCaret> memberOperatorBeforeCaret(const std::string& content,
                                                                 std::size_t caret);
}
