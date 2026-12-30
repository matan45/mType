#pragma once

#include <optional>
#include <string>
#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <utility>
#include <memory>
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/errors/SourceLocation.hpp"
#include "../../../mType/util/ReflectionLibraryErrors.hpp"
#include "../DocumentManager.hpp"
#include "../utils/ProjectConfigProvider.hpp"
#include "DeclaredFunctions.hpp"
#include "ImportSummary.hpp"

namespace ast::nodes::statements { class ProgramNode; }

namespace mtype::lsp {

// Forward declaration
struct Document;

/**
 * Resolves a document's imports, transitively, and registers the imported
 * symbols into the document's environment.
 *
 * Each imported file is parsed once and cached by canonical path. A cache
 * entry remembers the file's own resolved imports, so a cache hit still
 * walks the whole import graph; the compiler makes everything reachable
 * through imports visible, and so does this resolver (MYT-440). Every
 * depth resolves through the project config first (mt_modules aliases),
 * then relative to the importing file. The config is that of the document's
 * own project, for the imports of its imports too, as the compiler takes the
 * one of the script it was started with (MYT-756).
 *
 * Files open in the editor are read from their live buffer, not from
 * disk (MYT-426). The buffers are fed by DocumentManager for editor
 * documents only; a buffer change drops just that file's cache entry.
 */
class ImportResolver {
public:
    ImportResolver();

    /**
     * Set the project configuration for search path resolution
     */
    void setProjectConfig(std::shared_ptr<ProjectConfigProvider> config);

    /**
     * Resolve every import of `doc`, register the imported symbols into
     * `doc->environment` and `doc->symbolLocations`, and report what the
     * imports make visible.
     *
     * @param astIsCurrent true when `doc->ast` was produced from the
     *        current content. Otherwise the imports of the retained
     *        last-good AST are joined by those in the tokens of the
     *        current text, and the summary is marked incomplete.
     */
    ImportSummary resolveImports(Document* doc, bool astIsCurrent);

    /**
     * Drop every cached import. Call when the project configuration
     * changes. Open buffers are editor state and are kept.
     */
    void clearCache();

    /**
     * Drop one file's cached parse, so the next resolution re-reads it.
     * Exact when only the file's content changed: an entry never embeds
     * another file's symbols (a merge follows `nestedImports` and loads each
     * file's own entry), so no other entry goes stale.
     */
    void invalidate(const std::string& filePath);

    /**
     * A `.mt` file changed on disk. A content change invalidates just that
     * file. A created or deleted file clears the whole cache: it can
     * satisfy another file's missing import, or shadow a lower-priority
     * match in ProjectImports::resolveImport.
     */
    void fileChangedOnDisk(const std::string& filePath, bool existenceChanged);

    /**
     * The editor's live text for `filePath`; it wins over disk until
     * clearOpenBuffer. Unchanged text keeps the cached parse. Returns true
     * when the file read otherwise before, i.e. importers need a re-parse.
     */
    bool setOpenBuffer(const std::string& filePath, const std::string& content);

    /**
     * The editor closed `filePath`; reads go back to disk. Returns true
     * when the buffer differed from disk, i.e. importers may still hold
     * unsaved text and need a re-parse.
     */
    bool clearOpenBuffer(const std::string& filePath);

    /**
     * MYT-442 — every name `import ... from "<importPath>"`, written in
     * `fromFilePath`, makes visible: what its file and, transitively, the
     * files it imports declare (classes, interfaces, functions, annotation
     * types, top-level variables) plus the names and aliases their selective
     * imports list. That is the compiler's rule: even a selective import
     * compiles the whole file. nullopt when the answer isn't certain: a file
     * in the chain doesn't resolve or parse, an import in the chain is a
     * library one, or a file is "opaque" (an `@Builder` class, whose
     * generated companion isn't in the source, or top-level code that does
     * more than declare, which may have effects).
     */
    std::optional<std::unordered_set<std::string>> visibleNamesThrough(const std::string& fromFilePath,
                                                                       const std::string& importPath);

    /** The canonical path of the file that `importPath` names in `fromFilePath`; "" for none. */
    std::string importedFile(const std::string& fromFilePath, const std::string& importPath) const;

    /** One import statement, as far as resolution cares. */
    struct ImportSpec {
        std::string path;                 // as written, e.g. "./shapes/Circle.mt"
        bool library = false;             // `import lib ...`: not visible to the LS
        std::vector<std::string> names;   // selected names plus their aliases
        errors::SourceLocation location;  // unknown when the document does not parse
    };

private:
    /** An import of a file: the file it names, how it names it, and where. */
    struct NestedImport {
        std::string path;     // canonical
        std::string written;
        errors::SourceLocation location;
    };

    /** A parsed import target, cached by canonical path. */
    struct FileEntry {
        std::shared_ptr<environment::Environment> env;
        std::unordered_map<std::string, SymbolLocationInfo> locations;
        std::vector<NestedImport> nestedImports;       // its own imports that resolve
        std::unordered_set<std::string> typeNames;     // declared + selected + aliases
        bool selfComplete = true;                      // all its own imports resolved
        // MYT-442 — every top-level name it declares, plus its own selective
        // imports' names and aliases; and whether it is opaque (see above).
        std::unordered_set<std::string> declaredNames;
        bool closureOpaque = false;
        // MYT-718 — its first getClass() call, whether it is lib/reflect's
        // Class.mt, and the classes and interfaces it declares.
        std::optional<errors::SourceLocation> getClassCall;
        bool reflectionLibrary = false;
        std::vector<util::DeclaredType> types;
        std::vector<analysis::DeclaredFunction> functions;
    };

    // The files that the documents of one project import. Kept per project: an
    // entry's `nestedImports` are resolved by that project's rules.
    struct ProjectFiles {
        std::shared_ptr<const ProjectImports> rules;
        // Canonical path -> parsed file. Node-based, so pointers to entries
        // stay valid while new ones are inserted during a merge.
        std::unordered_map<std::string, FileEntry> entries;
    };

    // Goes from the file `start` along the imports, depth first, each file once:
    // `visit` gets its path and entry (null when it can't be read) and answers
    // whether to go on. A loop: a recursion would take native stack for each
    // file of an import chain.
    template <typename Visit>
    void forEachImportedFile(const std::string& start, std::unordered_set<std::string>& visited, Visit visit) {
        std::vector<std::string> ahead{start};
        while (!ahead.empty()) {
            const std::string path = std::move(ahead.back());
            ahead.pop_back();
            if (!visited.insert(path).second) continue;
            const FileEntry* entry = loadEntry(path);
            if (!visit(path, entry)) return;
            if (!entry) continue;
            for (auto nested = entry->nestedImports.rbegin(); nested != entry->nestedImports.rend(); ++nested) {
                ahead.push_back(nested->path);
            }
        }
    }

    /** Where merged symbols go: the importing document's state. */
    struct MergeTarget {
        std::shared_ptr<environment::Environment> env;
        std::unordered_map<std::string, SymbolLocationInfo>& locations;
        std::unordered_set<std::string>& typeNames;
    };

    bool mergeImport(const ImportSpec& spec, const std::string& fromPath,
                     MergeTarget& target, std::unordered_set<std::string>& visited);
    bool mergeFile(const std::string& path, MergeTarget& target,
                   std::unordered_set<std::string>& visited);
    const FileEntry* loadEntry(const std::string& path);
    // Makes `project_` the one of `filePath`, for all that follows.
    void enterProjectOf(const std::string& filePath);
    void forget(const std::string& path);

    // MYT-718 — ImportResolver_Reflection.cpp. The compiler's
    // services::ImplicitReflectionImport for a document: when it or a merged
    // file calls getClass() and no import brings lib/reflect, merges the
    // library's Class.mt too.
    void mergeImplicitReflection(const Document& doc, bool astIsCurrent, MergeTarget& target,
                                 std::unordered_set<std::string>& visited, ImportSummary& summary);
    // ImportResolver_Duplicates.cpp: a type or function declared both here and
    // in an imported file, or in two imported files.
    void reportDuplicateTypes(const Document& doc, const std::string& docPath,
                              const std::unordered_set<std::string>& visited, ImportSummary& summary);
    void reportDuplicateFunctions(const Document& doc, const std::string& docPath,
                                  const std::unordered_set<std::string>& visited, ImportSummary& summary);
    std::vector<std::string> importedFiles(const std::string& docPath,
                                           const std::unordered_set<std::string>& visited) const;
    std::optional<errors::SourceLocation> importThatBrings(const ast::nodes::statements::ProgramNode& program,
                                                           const std::string& docPath, const std::string& file);

    // ImportResolver_Cycles.cpp: an import that leads back to a file still
    // being imported.
    struct ImportWalk;
    void reportCircularImport(const Document& doc, const std::string& docPath, ImportSummary& summary);
    // ImportResolver_Libraries.cpp: an `import lib` that names no package.
    void reportUnknownLibrary(const Document& doc, ImportSummary& summary);
    std::optional<NestedImport> circularImportBelow(const NestedImport& import, ImportWalk& walk);
    const std::vector<NestedImport>* importsOf(const std::string& path, const ImportWalk& walk);

    void reportMissingProxyLibrary(const Document& doc, const std::string& docPath,
                                   const std::unordered_set<std::string>& visited, ImportSummary& summary) const;
    std::optional<errors::SourceLocation> importedGetClassCall(const std::unordered_set<std::string>& visited) const;
    std::string importedReflectionLibrary(const std::unordered_set<std::string>& visited) const;
    std::optional<util::LibraryNameClash> reflectionClash(const Document& doc, const std::string& classFile,
                                                          const std::unordered_set<std::string>& visited);
    util::StandardLibrarySearch librarySearch(const std::string& docPath,
                                              const std::unordered_set<std::string>& visited) const;
    std::optional<FileEntry> parseEntry(const std::string& path) const;
    bool readSource(const std::string& path, std::string& out) const;
    std::string resolveTarget(const std::string& fromFilePath,
                              const std::string& importPath) const;

    std::unordered_map<std::string, ProjectFiles> projects_;  // by .mtproj, "" for no project
    ProjectFiles* project_ = nullptr;  // that of the file whose imports are being resolved

    // Canonical path -> live editor text of a file open in the editor.
    std::unordered_map<std::string, std::string> openBuffers_;

    // Null in tests and before `initialize`: no file has a project.
    std::shared_ptr<ProjectConfigProvider> projectConfig_;
    const std::shared_ptr<const ProjectImports> noProject_ = std::make_shared<const ProjectImports>();
};

} // namespace mtype::lsp
