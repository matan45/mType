#pragma once

#include "../../../mType/token/Token.hpp"
#include "../utils/TokenOffsets.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace mtype::lsp::analysis
{
    // MYT-433 / MYT-435 — what the cursor's token declares, read from the
    // document's tokens (current text) rather than the AST, whose anchors
    // don't sit on declaration names. Cursor positions are 0-based.

    inline constexpr std::size_t kNoToken = static_cast<std::size_t>(-1);

    // The IDENTIFIER token the cursor is on (or just after), or kNoToken.
    std::size_t identifierTokenAt(const std::vector<token::Token>& tokens, int line, int character);

    // The `function` keyword declaring the name at `nameIdx`: right before
    // it, or before the method's own type parameters (`function <R> map(`,
    // `function <K extends Comparable<K>> sortedBy(`), or `async` and those.
    // kNoToken when the name isn't being declared by `function`.
    std::size_t functionKeywordBefore(const std::vector<token::Token>& tokens, std::size_t nameIdx);

    // The innermost class or interface whose body holds token `index`; "" at
    // top level (or inside a function's body outside any type). `offsets` are
    // those of the text the tokens were lexed from.
    std::string enclosingTypeName(const std::vector<token::Token>& tokens, const utils::TokenOffsets& offsets,
                                  std::size_t index);

    // `[modifiers] function name(params)` declared in a class or interface
    // body, with the cursor on `name`.
    struct MethodDeclaration
    {
        std::string owner;      // the declaring class / interface
        std::string name;
        std::size_t arity = 0;  // top-level parameters
        bool isStatic = false;
        int line = 0;           // 0-based line of the name
    };

    std::optional<MethodDeclaration> methodDeclarationAt(const std::vector<token::Token>& tokens,
                                                         const utils::TokenOffsets& offsets, int line, int character);
}
