#pragma once

#include "ReferenceCandidates.hpp"
#include "../protocol/CancellationToken.hpp"

#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace mtype::lsp { class DocumentManager; }

namespace mtype::lsp::analysis
{
    class WorkspaceSymbolIndex;

    // MYT-756 — which files make up a program, for one request. A program is a
    // file and all that it imports, at any depth. A name is declared once in a
    // program, and a file uses what any other file of it declares, imported or
    // not. So the same name in two files means the same only if a program has
    // both.
    //
    // Files are canonical paths (canonicalPath). An open document counts with
    // its text, any other file with the one on disk.
    class ImportGraph
    {
    public:
        using Files = std::unordered_set<std::string>;

        // Importing files are looked for among the documents and, with an
        // index, in the workspace. Borrows everything.
        ImportGraph(const DocumentManager& documents, const ReferenceCandidates& candidates,
                    const WorkspaceSymbolIndex* index, const CancellationToken& cancellation);

        // `file` and all that it imports. As for the others below, the
        // result is there until the next join().
        const Files& importsOf(const std::string& file);

        // All files of the programs that have `file`.
        const Files& programsWith(const std::string& file);

        // The files that the programs with `file` start from: no other file
        // imports them. In the order of their names.
        std::vector<std::string> rootsOf(const std::string& file);

        // From now on as if `file` imported `other`.
        void join(const std::string& file, const std::string& other);

        // What was joined to `file` or a file it imports.
        std::vector<std::string> joinedTo(const std::string& file);

    private:
        struct Import
        {
            std::string file;  // the importing one, a path or a URI
            std::string path;  // as written
        };
        using Next = std::function<const std::vector<std::string>&(const std::string&)>;

        const std::vector<std::string>& directImports(const std::string& file);
        const std::vector<std::string>& directImporters(const std::string& file);
        Files reachedFrom(std::vector<std::string> files, const Next& next) const;
        std::string resolved(const std::string& file, const std::string& path);
        void readImports();

        const DocumentManager& documents_;
        const ReferenceCandidates& candidates_;
        const WorkspaceSymbolIndex* index_;
        const CancellationToken& cancellation_;
        bool isRead_ = false;  // importsByName_, once somebody asks for importing files
        std::unordered_map<std::string, std::vector<Import>> importsByName_;  // by the name of the imported file
        std::unordered_map<std::string, std::vector<std::string>> joined_;
        std::unordered_map<std::string, std::string> resolved_;               // folder and path → file
        std::unordered_map<std::string, std::vector<std::string>> directImports_;
        std::unordered_map<std::string, std::vector<std::string>> directImporters_;
        std::unordered_map<std::string, Files> importsOf_;
        std::unordered_map<std::string, Files> programsWith_;
    };
}
