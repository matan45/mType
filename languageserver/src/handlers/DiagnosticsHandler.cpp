#include "DiagnosticsHandler.hpp"
#include "../utils/PathText.hpp"
#include "../utils/UriUtils.hpp"
#include "../utils/LspDiagnosticConverter.hpp"
#include "../imports/ImportStatements.hpp"

#include "../../../mType/diagnostics/DiagnosticBuilder.hpp"
#include "../../../mType/diagnostics/ErrorCodeRegistry.hpp"
#include "../../../mType/errors/SourceLocation.hpp"

#include <filesystem>

namespace fs = std::filesystem;

namespace mtype::lsp
{
    DiagnosticsHandler::DiagnosticsHandler(DocumentManager* docMgr)
        : documentManager_(docMgr)
    {
    }

    void DiagnosticsHandler::setPublisher(DiagnosticPublisher publisher)
    {
        publisher_ = std::move(publisher);
    }

    void DiagnosticsHandler::setProjectConfig(std::shared_ptr<ProjectConfigProvider> config)
    {
        projectConfig_ = std::move(config);
    }

    void DiagnosticsHandler::publishDiagnostics(const std::string& uri)
    {
        auto doc = documentManager_->getDocument(uri);
        if (!doc) return;

        auto diagnostics = analyzeDiagnostics(doc);

        if (publisher_)
        {
            publisher_(uri, diagnostics);
        }
    }

    std::vector<Diagnostic> DiagnosticsHandler::analyzeDiagnostics(const Document* doc)
    {
        std::vector<Diagnostic> result;

        if (!doc) return result;

        // MYT-35 — Convert each shared core Diagnostic into the LSP wire
        // type via LspDiagnosticConverter. No regex on exception strings;
        // the structured spans, codes, notes, and secondary spans flow
        // directly through. The doc->diagnostics list is populated by
        // DocumentManager::parseDocument from caught exceptions.
        for (const auto& core : doc->diagnostics)
        {
            result.push_back(toLspDiagnostic(core, doc->uri));
        }

        // Import path validation produces core diagnostics too, then we
        // convert through the same path so the rendering is uniform.
        auto importDiagnostics = validateImportPaths(doc);
        result.insert(result.end(),
                      importDiagnostics.begin(),
                      importDiagnostics.end());

        return result;
    }

    std::vector<Diagnostic> DiagnosticsHandler::validateImportPaths(const Document* doc)
    {
        std::vector<Diagnostic> result;

        if (!doc) return result;

        for (const auto& imported : imports::scanImportedPaths(doc->tokens, doc->content))
        {
            if (!isImportMissing(doc->uri, imported.path)) continue;

            // Without its quotes.
            const auto& place = doc->tokens[imported.token].location;
            const int length = static_cast<int>(imported.path.size());
            const errors::SourceLocation start(doc->uri, place.getLine(), place.getColumn() + 1);
            const errors::SourceLocation end(doc->uri, place.getLine(), place.getColumn() + 1 + length);
            const auto coreDiag = diagnostics::DiagnosticBuilder(diagnostics::codes::FileError)
                                      .withMessage("cannot find module '" + imported.path + "'")
                                      .withPrimaryRange(start, end, "module not found")
                                      .withSourceException("ImportResolver")
                                      .build();
            result.push_back(toLspDiagnostic(coreDiag, doc->uri));
        }
        return result;
    }

    bool DiagnosticsHandler::isImportMissing(const std::string& uri, const std::string& importPath) const
    {
        // First with the project's search paths and aliases, then next to the file.
        const std::string file = UriUtils::uriToFilePath(uri);
        const auto rules = projectConfig_ ? projectConfig_->configFor(file) : nullptr;
        if (rules && rules->isLoaded())
        {
            const std::string baseDir = PathText::toUtf8(PathText::toPath(file).parent_path());
            if (!rules->resolveImport(baseDir, importPath).empty() || rules->mayBeOutside(importPath)) return false;
        }
        return !fs::exists(PathText::toPath(resolveImportPath(uri, importPath)));
    }

    std::string DiagnosticsHandler::resolveImportPath(const std::string& baseUri, const std::string& relativePath)
    {
        std::string basePath = UriUtils::uriToFilePath(baseUri);

        try
        {
            fs::path currentFilePath = PathText::toPath(basePath);
            fs::path currentDir = currentFilePath.parent_path();
            fs::path targetPath = currentDir / PathText::toPath(relativePath);
            return PathText::toUtf8(targetPath.lexically_normal());
        }
        catch (...)
        {
            return "";
        }
    }
} // namespace mtype::lsp
