#include "ImportManager.hpp"
#include "../lexer/Lexer.hpp"
#include "../parser/Parser.hpp"
#include "../ast/nodes/statements/ImportNode.hpp"
#include "../ast/utils/ImportClosure.hpp"
#include "../errors/CircularImportException.hpp"
#include <stdexcept>
#include <utility>

namespace services
{
    using namespace ast;
    using namespace lexer;
    using namespace parser;

    ImportManager::ImportManager() : baseDirectory(".")
    {
    }

    ImportManager::~ImportManager()
    {
        clearCache();
    }

    ASTNode* ImportManager::parseAndCacheAST(const std::string& rawPath)
    {
        std::string resolvedPath = resolvePath(rawPath);

        auto it = astCache.find(resolvedPath);
        if (it != astCache.end())
        {
            return it->second.get();
        }

        Lexer lexer(resolvedPath);
        // Pass nullptr for ImportManager since we don't handle nested imports
        // during parsing — they're handled during the evaluation phase below.
        Parser parser(lexer, nullptr);
        std::unique_ptr<ASTNode> ast = parser.parseProgram();

        ASTNode* astPtr = ast.get();
        astCache[resolvedPath] = std::move(ast);
        importedFiles.insert(resolvedPath);

        return astPtr;
    }

    void ImportManager::clearCache()
    {
        astCache.clear();
        importedFiles.clear();
        evaluatedFiles.clear();
        beingEvaluated.clear();
    }

    bool ImportManager::isImported(const std::string& rawPath)
    {
        return safeCheckInSet(rawPath, importedFiles, false);
    }

    bool ImportManager::isEvaluated(const std::string& rawPath)
    {
        return safeCheckInSet(rawPath, evaluatedFiles, true);
    }

    void ImportManager::markAsEvaluated(const std::string& rawPath)
    {
        try
        {
            std::string resolvedPath = resolvePathConsistently(rawPath);
            evaluatedFiles.insert(resolvedPath);
        }
        catch (const std::exception&)
        {
            // Ignore errors when marking as evaluated.
        }
    }

    bool ImportManager::isBeingEvaluated(const std::string& rawPath)
    {
        return safeCheckInSet(rawPath, beingEvaluated, true);
    }

    std::vector<std::string> ImportManager::getImportedFiles() const
    {
        return std::vector<std::string>(importedFiles.begin(), importedFiles.end());
    }

    void ImportManager::resolveAllImports(ast::ASTNode* root,
                                          const std::function<void(ast::ASTNode*)>& onFileResolved)
    {
        const CurrentFileScope currentFile(*this);
        beingEvaluated.clear();  // an error may have ended an earlier call

        std::vector<OpenFile> open;  // each imported by the one before
        open.push_back({root, currentFilePath, ast::utils::importsIn(root)});
        while (!open.empty())
        {
            OpenFile& file = open.back();
            if (file.next < file.imports.size())
            {
                currentFilePath = file.path;
                if (auto imported = resolveImport(*file.imports[file.next++])) open.push_back(std::move(*imported));
                continue;
            }
            if (open.size() > 1)
            {
                if (onFileResolved) onFileResolved(file.ast);
                beingEvaluated.erase(resolvePathConsistently(file.path));
                markAsEvaluated(file.path);
            }
            open.pop_back();
        }
    }

    void ImportManager::keepCircularImports()
    {
        circularImportsKept = true;
    }

    std::optional<ImportManager::OpenFile> ImportManager::resolveImport(ast::ImportNode& import)
    {
        // Library imports are resolved by LibraryLinker, not ImportManager.
        if (import.isLibraryImport())
        {
            markLibraryLoaded(import.getLibraryName());
            return std::nullopt;
        }

        // A resolved import had the imports of its file resolved with it.
        if (import.getImportedAST()) return std::nullopt;

        const std::string resolvedPath = resolvePath(import.getFilePath());
        const bool circular = isBeingEvaluated(resolvedPath);
        if (circular && !circularImportsKept)
        {
            throw errors::CircularImportException(import.getFilePath(), import.getLocation());
        }

        // resolvedPath, not the path as written: resolved once.
        ASTNode* importedAST = parseAndCacheAST(resolvedPath);
        import.setImportedAST(importedAST);
        if (circular || isEvaluated(resolvedPath)) return std::nullopt;

        beingEvaluated.insert(resolvePathConsistently(resolvedPath));
        return OpenFile{importedAST, resolvedPath, ast::utils::importsIn(importedAST)};
    }

    bool ImportManager::isLibraryLoaded(const std::string& libraryName) const
    {
        return loadedLibraries.count(libraryName) > 0;
    }

    void ImportManager::markLibraryLoaded(const std::string& libraryName)
    {
        loadedLibraries.insert(libraryName);
    }
}
