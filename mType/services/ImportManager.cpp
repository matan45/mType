#include "ImportManager.hpp"
#include "ParsedFiles.hpp"
#include "../ast/nodes/statements/ImportNode.hpp"
#include "../ast/utils/ImportClosure.hpp"
#include "../errors/CircularImportException.hpp"
#include "../errors/FileException.hpp"
#include <stdexcept>
#include <utility>

namespace services
{
    using namespace ast;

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

        std::unique_ptr<ASTNode> ast = parsedFiles ? parsedFiles->copyOf(resolvedPath) : ParsedFiles::parse(resolvedPath);

        ASTNode* astPtr = ast.get();
        astCache[resolvedPath] = std::move(ast);
        importedFiles.insert(resolvedPath);

        return astPtr;
    }

    void ImportManager::shareParsedFiles(std::shared_ptr<ParsedFiles> shared)
    {
        parsedFiles = std::move(shared);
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
        // The compiler has the library's types already: project::PackageLinker.
        if (import.isLibraryImport())
        {
            const std::string& library = import.getLibraryName();
            if (!libraryImports || libraryImports->names.count(library)) return std::nullopt;
            const auto problem = libraryImports->problems.find(library);
            const bool isKnown = problem != libraryImports->problems.end();
            throw errors::FileException(
                util::libraryImportMessage(library, isKnown ? problem->second : libraryImports->otherwise),
                import.getLocation());
        }

        // A resolved import had the imports of its file resolved with it.
        if (import.getImportedAST()) return std::nullopt;

        const std::string resolvedPath = resolveImportPath(import);
        const bool circular = isBeingEvaluated(resolvedPath);
        if (circular && !circularImportsKept)
        {
            throw errors::CircularImportException(import.getFilePath(), import.getLocation());
        }

        ASTNode* importedAST = nullptr;
        try
        {
            // resolvedPath, not the path as written: resolved once.
            importedAST = parseAndCacheAST(resolvedPath);
        }
        catch (errors::FileException& e)
        {
            // A folder, or a file that cannot be read.
            e.setLocation(import.getLocation());
            throw;
        }
        import.setImportedAST(importedAST);
        if (circular || isEvaluated(resolvedPath)) return std::nullopt;

        beingEvaluated.insert(resolvePathConsistently(resolvedPath));
        return OpenFile{importedAST, resolvedPath, ast::utils::importsIn(importedAST)};
    }

    void ImportManager::setLibraryImports(LibraryImports imports)
    {
        libraryImports = std::move(imports);
    }
}
