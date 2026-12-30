#pragma once
#include <string>
#include <unordered_set>
#include <unordered_map>
#include <vector>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <filesystem>
#include "../ast/ASTNode.hpp"
#include "../util/LibraryImportMessage.hpp"

namespace services
{
    using namespace ast;

    class ParsedFiles;

    // MYT-757: the libraries an `import lib` may name, and what the error says
    // of a package that cannot be used and of any other name.
    struct LibraryImports
    {
        std::unordered_set<std::string> names;
        std::map<std::string, std::string> problems;
        std::string otherwise = util::NO_PROJECT_HAS_PACKAGE;
    };

    class ImportManager
    {
    private:
        // Track imported files to avoid duplicates
        std::unordered_set<std::string> importedFiles;

        // Track evaluated files to avoid re-evaluation
        std::unordered_set<std::string> evaluatedFiles;

        // Track files currently being evaluated for circular import detection
        std::unordered_set<std::string> beingEvaluated;
        bool circularImportsKept = false;

        // Cache parsed ASTs
        std::unordered_map<std::string, std::unique_ptr<ASTNode>> astCache;

        // Where the trees come from; null: this manager parses for itself.
        std::shared_ptr<ParsedFiles> parsedFiles;

        // Original base directory (never changes after initialization)
        std::string baseDirectory;

        // SECURITY: optional project root(s) for path-traversal containment.
        // When non-empty, all resolved import paths must canonicalize to a
        // location inside one of these directories. When empty (the default
        // — used by ad-hoc scripts and tests), no containment check is
        // performed. Only project builds (ProjectBuilder) opt in.
        // The first entry is the primary project root; additional entries
        // are added for workspace member projects.
        std::vector<std::string> allowedRoots;

        // MYT-718: the standard library folders the compiler itself imports
        // from. Accepted beside allowedRoots, but never turn containment on.
        std::vector<std::string> trustedDirectories;

        // Current file being processed (for resolving relative imports)
        std::string currentFilePath;

        // Project-level search paths for imports
        std::vector<std::string> searchPaths;

        // Path aliases (e.g., @core -> lib/core)
        std::unordered_map<std::string, std::string> pathAliases;

        std::optional<LibraryImports> libraryImports;

        // A file whose imports are being resolved, and how far that has come.
        struct OpenFile
        {
            ast::ASTNode* ast;
            std::string path;
            std::vector<ast::ImportNode*> imports;
            size_t next = 0;
        };

    public:
        // Puts the current file path back at its end.
        class CurrentFileScope
        {
        public:
            explicit CurrentFileScope(ImportManager& manager)
                : manager(manager), savedPath(manager.currentFilePath)
            {
            }
            ~CurrentFileScope() { manager.currentFilePath.swap(savedPath); }
            CurrentFileScope(const CurrentFileScope&) = delete;
            CurrentFileScope& operator=(const CurrentFileScope&) = delete;

        private:
            ImportManager& manager;
            std::string savedPath;
        };

        explicit ImportManager();

        ~ImportManager();

        // Set the base directory for relative imports
        void setBaseDirectory(const std::string& dir);

        // SECURITY: opt in to project-root containment for imports. When
        // set, every resolved import must canonicalize to a path inside
        // `root`; otherwise FileException is thrown. Leave unset for
        // ad-hoc scripts where the lib/ directory may live outside the
        // script's own folder.
        void setProjectRoot(const std::string& root);

        // SECURITY: add an additional allowed root for imports. Used by
        // workspace builds to allow cross-project imports between member
        // projects while maintaining path-traversal protection.
        void addAllowedRoot(const std::string& root);

        // MYT-718: accept imports from the standard library folder the
        // compiler chose. Unlike addAllowedRoot, does not opt an ad-hoc script
        // in to containment.
        void trustDirectory(const std::string& directory);

        // The project root imports must stay inside; empty without containment.
        std::string getProjectRoot() const;

        // The search paths in order and the alias targets by alias name, as
        // directories resolved against the base directory.
        std::vector<std::string> searchDirectories() const;
        std::vector<std::string> aliasDirectories() const;

        // Get/Set current file path (for nested import resolution)
        std::string getCurrentFilePath() const;
        void setCurrentFilePath(const std::string& path);

        // Configure project-level import settings
        void setSearchPaths(const std::vector<std::string>& paths);
        void setPathAliases(const std::unordered_map<std::string, std::string>& aliases);

        // Allows imports from the search paths and alias targets set above. A
        // project file names them, so they may lie outside the project root.
        void allowDeclaredDirectories();

        // Resolve relative and absolute paths
        std::string resolvePath(const std::string& path);

        // resolvePath of an import's file; an error names the import's place.
        std::string resolveImportPath(const ast::ImportNode& import);

        // Resolve path consistently relative to base directory (for evaluation tracking)
        std::string resolvePathConsistently(const std::string& path);

        
        // Parse and cache AST only (no evaluation) - for clean architecture
        ASTNode* parseAndCacheAST(const std::string& rawPath);

        // Takes the parsed files from a build that compiles several scripts.
        void shareParsedFiles(std::shared_ptr<ParsedFiles> shared);

        // Clear import cache (useful for REPL or hot reload)
        void clearCache();

        // Check if a file has been imported
        bool isImported(const std::string& rawPath);
        
        // Check if a file has been evaluated
        bool isEvaluated(const std::string& rawPath);
        
        // Mark a file as evaluated
        void markAsEvaluated(const std::string& rawPath);

        // Get list of imported files
        std::vector<std::string> getImportedFiles() const;

        // Resolves all imports in an AST and in the files they name, however
        // long the chain: one file after another, not inside one another.
        // Calls `onFileResolved` with each file, dependencies first. Throws on
        // a circular import.
        void resolveAllImports(ast::ASTNode* root,
                               const std::function<void(ast::ASTNode*)>& onFileResolved = {});

        // Resolve circular imports instead: the dependency graph shows them.
        void keepCircularImports();

        // Until this is called any library may be named: the dependency graph
        // is about files.
        void setLibraryImports(LibraryImports imports);

    private:
        // Import resolution helpers. resolveImport returns the file when its
        // own imports are still to be resolved.
        std::optional<OpenFile> resolveImport(ast::ImportNode& import);
        bool isBeingEvaluated(const std::string& rawPath);

        // Path resolution and checking helpers
        bool safeCheckInSet(const std::string& rawPath,
                           const std::unordered_set<std::string>& set,
                           bool useConsistentResolve);
        std::filesystem::path normalizeFilePath(const std::filesystem::path& filePath,
                                               bool allowFallback);

        // MYT-626: resolvePath / resolvePathConsistently without their memo.
        std::string resolvePathUncached(const std::string& path);
        std::string resolvePathConsistentlyUncached(const std::string& path);

        // MYT-626: results of resolvePath (keyed by the importing file's
        // directory and the path as written) and of resolvePathConsistently
        // (keyed by the path). Each resolution canonicalizes through the file
        // system (open, final-path query, close); an import closure asks for
        // the same few dozen paths hundreds of times, from the resolver, the
        // compiler and the evaluated/imported bookkeeping. An ImportManager
        // serves one parse or compile, during which files do not move; the
        // setters that change what a path resolves to drop both memos. A
        // failed resolution is not remembered.
        std::unordered_map<std::string, std::string> resolvedPathMemo;
        std::unordered_map<std::string, std::string> consistentPathMemo;
        void forgetResolvedPaths();

        // SECURITY: ensure a resolved path lives inside baseDirectory.
        // Throws errors::FileException on path-traversal attempts. Used by
        // resolvePath() to reject absolute or `..`-laden imports that would
        // otherwise reach files outside the project root. The check uses
        // canonical() + iterator-mismatch on path components so it cannot be
        // bypassed by a sibling directory with the same prefix
        // (e.g. "/projectroot-evil/").
        void enforceWithinProjectRoot(const std::filesystem::path& resolved,
                                      const std::string& originalPath);
    };
}
