#pragma once

#include "ProgramTypes.hpp"
#include "../analysis/ImportGraph.hpp"
#include "../analysis/ReferenceCandidates.hpp"
#include "../protocol/CancellationToken.hpp"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace environment { class Environment; }
namespace mtype::lsp { class DocumentManager; struct Document; }
namespace mtype::lsp::analysis { class WorkspaceSymbolIndex; }

namespace mtype::lsp {

// MYT-756 — what the names in a file mean across all programs with that file,
// for one request. A file may use what it does not import, because a program
// imports both; its own environment lacks the types to tell.
class ProgramNames {
public:
    using Files = std::vector<std::string>;  // canonical paths, sorted
    using EnvironmentPtr = std::shared_ptr<environment::Environment>;

    // `index` may be null: then only the open documents are known.
    ProgramNames(DocumentManager& documents, const analysis::WorkspaceSymbolIndex* index,
                 const CancellationToken& cancellation);

    // Loads the files that have the name: those that `doc` imports, or all of
    // the workspace. The latter waits until the workspace is read.
    void loadImportsWith(const std::string& name, const Document& doc);
    void loadAllWith(const std::string& name);

    // The open documents and the loaded ones.
    std::vector<const Document*> documents() const;

    analysis::ImportGraph& imports() { return imports_; }
    ProgramTypes& types() { return types_; }

    // The files whose top-level function or script variable `name` is the one
    // meant in `file`. Of the documents() only.
    Files functionFiles(const std::string& name, const std::string& file);
    Files variableFiles(const std::string& name, const std::string& file);

    // The environments of the programs with `doc`, for meaningsOf: its own
    // with all that the program imports. Empty when that adds nothing.
    const std::vector<EnvironmentPtr>& environmentsOf(const Document& doc);

    // For a file that no program connects with the types it uses, or with the
    // function `name`: joins it to the file that declares them, if there is
    // only one in the workspace.
    void joinDeclaring(const Document& doc, const std::string& name);

private:
    // In any program.
    Files declaringFunction(const std::string& name) const;
    Files declaringType(const std::string& name) const;
    EnvironmentPtr environmentOf(const Document& doc, const std::string& root);

    DocumentManager& documents_;
    const analysis::WorkspaceSymbolIndex* index_;
    const CancellationToken& cancellation_;
    analysis::ReferenceCandidates candidates_;
    analysis::ImportGraph imports_;
    ProgramTypes types_;
    std::unordered_map<std::string, std::vector<EnvironmentPtr>> environments_;  // by canonical path
};

} // namespace mtype::lsp
