#pragma once

#include "../protocol/CancellationToken.hpp"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace mtype::lsp { class DocumentManager; struct Document; }

namespace mtype::lsp::analysis
{
    class WorkspaceSymbolIndex;

    // MYT-756 — the documents a workspace-wide search looks at: every document
    // that is open, and the closed files whose text has the searched name.
    // Those are read from disk, parsed as disk snapshots and dropped again
    // with this object, so an answer never depends on what an earlier request
    // loaded.
    class ReferenceCandidates
    {
    public:
        // Without an index there are no closed files of the workspace.
        // `cancellation` is asked before each file that is read.
        ReferenceCandidates(DocumentManager& documents, const WorkspaceSymbolIndex* index,
                            const CancellationToken& cancellation = CancellationToken::none());
        ~ReferenceCandidates();
        ReferenceCandidates(const ReferenceCandidates&) = delete;
        ReferenceCandidates& operator=(const ReferenceCandidates&) = delete;

        // Loads the closed files that have `name` as a whole word: those of the
        // workspace, or `files` (paths or URIs). The workspace's are the ones
        // that its scan walked over, not those it has indexed: a file that
        // declares nothing or does not parse counts too, and a search that
        // runs beside the scan misses none.
        void addFilesWith(const std::string& name);
        void addFilesWith(const std::string& name, const std::vector<std::string>& files);

        // The document of one file (a path or a URI), loaded if it is closed;
        // null when it can't be read.
        const Document* addFile(const std::string& file);

        // The same without loading it: null for a closed file that no call
        // above has loaded.
        const Document* documentOf(const std::string& file) const;

        // The open documents, then the loaded files, each by URI: "the first
        // that declares it" is the same one for the same request.
        const std::vector<std::string>& uris() const { return uris_; }

    private:
        const Document* load(const std::string& file, const std::string& text);

        DocumentManager& documents_;
        const WorkspaceSymbolIndex* index_;
        const CancellationToken& cancellation_;
        std::vector<std::string> uris_;
        std::size_t openCount_ = 0;  // uris_ from here on are loaded files
        std::unordered_map<std::string, std::string> uriOf_;  // canonical path → its URI in uris_
    };

    // Whether `text` has `name` as a whole word.
    bool mentions(const std::string& text, const std::string& name);

    // The one spelling of a file's path; `file` is a path or a URI.
    std::string canonicalPath(const std::string& file);
}
