#pragma once

#include <memory>
#include <string>
#include <vector>

#include "RenameScope.hpp"
#include "../DocumentManager.hpp"
#include "../analysis/WorkspaceSymbolIndex.hpp"
#include "../utils/LSPTypes.hpp"

namespace mtype::lsp {

// MYT-294 — Safe symbol rename.
//
// Two design rules separate this from ReferencesHandler:
//   1. Occurrences come from the lexer's already-produced token stream
//      (Document::tokens) and only IDENTIFIER tokens are considered.
//      This excludes comments (the lexer drops them), string/number
//      literals, keywords, and operators by construction — no regex
//      over raw source text.
//   2. prepareRename rejects keywords, builtins (anything defined under
//      `/lib/`), tokens whose source span is a non-IDENTIFIER type, and
//      symbols whose identity cannot be made unambiguous in v1
//      (e.g., a member name shared by two unrelated classes).
//
// Which documents are edited, open or not, is RenameScope's answer.
class RenameHandler {
public:
    explicit RenameHandler(DocumentManager* docMgr,
                           std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex = nullptr);

    struct PrepareResult {
        bool ok = false;
        Range range{};
        std::string error;
    };

    struct RenameResult {
        bool ok = false;
        WorkspaceEdit edit{};
        std::string error;
    };

    PrepareResult prepareRename(const std::string& uri, const Position& position);

    RenameResult rename(const std::string& uri,
                        const Position& position,
                        const std::string& newName,
                        const CancellationToken& cancellation = CancellationToken::none());

private:
    // Identifier rules — ASCII-only per MYT-294 v1 scope.
    static bool isValidIdentifier(const std::string& s);
    static bool isReservedKeyword(const std::string& s);
    static bool isAsciiLine(const std::string& line);

    // Classify the symbol the cursor points at. Fills `target` and `range`
    // (the identifier at the cursor) and returns true on success; on failure
    // returns false and writes a user-facing message into `error`.
    bool classifyTarget(const std::string& uri,
                        const Position& position,
                        RenameTarget& target,
                        Range& range,
                        std::string& error) const;

    // Finds the declaration of the name in `target`, whose token is the
    // `index`-th of `doc`. False when there is none: a rename of the name in
    // this file alone would silently leave the others behind.
    bool findDeclaration(const Document& doc,
                         const Position& position,
                         std::size_t index,
                         RenameTarget& target) const;

    // The imported file that declares the script variable `name`, "" for none.
    std::string importedVariableFile(const Document& doc, const std::string& name) const;

    // The edits in one document: each IDENTIFIER token that is the target's name.
    std::vector<TextEdit> editsIn(const Document& doc,
                                  const RenameTarget& target,
                                  const std::string& newName) const;

    DocumentManager* documentManager_;
    std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex_;
};

} // namespace mtype::lsp
