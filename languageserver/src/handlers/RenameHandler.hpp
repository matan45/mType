#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>

#include "RenameTarget.hpp"
#include "../DocumentManager.hpp"
#include "../analysis/WorkspaceSymbolIndex.hpp"
#include "../utils/LSPTypes.hpp"

namespace mtype::lsp {

class RenameScope;

// MYT-294 — Safe symbol rename.
//
// Three design rules:
//   1. Occurrences come from the lexer's already-produced token stream
//      (Document::tokens) and only IDENTIFIER tokens are considered.
//      This excludes comments (the lexer drops them), string/number
//      literals, keywords, and operators by construction — no regex
//      over raw source text.
//   2. MYT-756 — each of them is decided by what it means (NameMeaning), in
//      all programs with the declaration (RenameScope). One that can't be
//      decided fails the rename, with its place: a rename is right or refused.
//      So does a new name that is taken there (RenameConflicts).
//   3. prepareRename rejects keywords, names of the standard library,
//      tokens whose source span is a non-IDENTIFIER type, and
//      names without a declaration. It looks no further than it has to; the
//      rename can still be refused.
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

    PrepareResult prepareRename(const std::string& uri, const Position& position,
                                const CancellationToken& cancellation = CancellationToken::none());

    RenameResult rename(const std::string& uri,
                        const Position& position,
                        const std::string& newName,
                        const CancellationToken& cancellation = CancellationToken::none());

private:
    // Identifier rules — ASCII-only per MYT-294 v1 scope.
    static bool isValidIdentifier(const std::string& s);
    static bool isReservedKeyword(const std::string& s);

    // Each of these fails with a user-facing message in `error`.
    std::optional<std::size_t> tokenAt(const std::string& uri, const Position& position, std::string& error) const;
    std::optional<RenameTarget> targetAt(ProgramNames& names, const Document& doc, std::size_t token,
                                         std::string& error) const;
    bool collectEdits(ProgramNames& names, RenameScope& scope, const std::string& newName,
                      const CancellationToken& cancellation, WorkspaceEdit& edit, std::string& error) const;

    DocumentManager* documentManager_;
    std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex_;
};

} // namespace mtype::lsp
