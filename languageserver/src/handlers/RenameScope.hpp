#pragma once

#include "NameUses.hpp"
#include "../analysis/ReferenceCandidates.hpp"
#include "../protocol/CancellationToken.hpp"

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace mtype::lsp { class DocumentManager; struct Document; }
namespace mtype::lsp::analysis { class WorkspaceSymbolIndex; class WorkspaceTypeGraph; }

namespace mtype::lsp {

// What a rename changes, and the file that declares it.
struct RenameTarget {
    enum class Kind {
        TopLevel,        // a class, interface or function
        Member,          // a method or field of `declaringClass`
        ScriptVariable,  // a variable of the top-level code: importing files see it
        Local
    };

    std::string name;
    Kind kind = Kind::Local;
    std::string declaringClass;  // for Member
    std::string declaringFile;   // a path or a URI

    // For Local: the use at the cursor, nothing when the scopes don't tell
    // (a type parameter, or a file that does not parse).
    std::optional<callhier::NameUse> use;
};

// Whether the scopes in `doc` tell which of its names are `target`, a variable.
bool isKnownByScope(const Document& doc, const RenameTarget& target);

// Built-in heuristic: a file whose path has a "/lib/" segment is one of the
// standard library, whose names can't be renamed.
bool isUnderLib(const std::string& file);

// MYT-756 — the documents that a rename has to edit: those that see the
// declaration or use the name without importing it. Closed files of the
// workspace are searched like open ones. Only a variable can be told apart from
// the same name of something else in one document. For the others a document
// that sees both fails the rename instead of being edited wrongly or left out.
class RenameScope {
public:
    // Closed files stay loaded as long as this object lives.
    RenameScope(DocumentManager& documents, const analysis::WorkspaceSymbolIndex* index, RenameTarget target,
                const CancellationToken& cancellation);

    // Fills `uris` for a rename asked for in the open document `origin`.
    // False, with `error` for the user, when it can't be done.
    bool collect(const std::string& origin, std::vector<std::string>& uris, std::string& error);

private:
    bool collectFamily(std::string& error);
    bool isEdited(const Document& doc) const;
    bool seesTarget(const Document& doc) const;
    bool usesWithoutImport(const Document& doc) const;
    bool isDeclaredOnce(const std::string& name, const std::string& file) const;
    bool isUnambiguous(const Document& doc, std::string& error) const;
    bool variableIsUnambiguous(const Document& doc, std::string& error) const;
    bool isTargetFile(const std::string& file) const;

    DocumentManager& documents_;
    const analysis::WorkspaceTypeGraph* graph_;
    RenameTarget target_;
    const CancellationToken& cancellation_;
    std::string targetPath_;  // canonical path of the declaring file
    analysis::ReferenceCandidates candidates_;
    // For Member: the types whose member is the same one, because one
    // overrides or implements the other, and the files that declare them.
    std::unordered_map<std::string, std::string> family_;
};

} // namespace mtype::lsp
