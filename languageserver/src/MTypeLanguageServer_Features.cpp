#include "MTypeLanguageServer.hpp"
#include "protocol/RequestParams.hpp"
#include "utils/JsonArray.hpp"

// Request bodies for the features that read the code. Split from
// MTypeLanguageServer.cpp, which keeps the routing and the error replies.

namespace mtype::lsp
{
    using namespace RequestParams;

    json MTypeLanguageServer::handleCompletion(const json& params)
    {
        return toJsonArray(completionHandler_->handleCompletion(documentUri(params), position(params)));
    }

    // The client echoes the original CompletionItem, with the opaque `data`
    // blob the server stamped, so the documentation can be filled in lazily.
    json MTypeLanguageServer::handleCompletionItemResolve(const json& params)
    {
        const auto item = decode([&]() { return params.get<CompletionItem>(); });
        return completionHandler_->resolveCompletion(item).toJson();
    }

    json MTypeLanguageServer::handleHover(const json& params)
    {
        const auto hover = hoverHandler_->handleHover(documentUri(params), position(params));
        return hover ? hover->toJson() : json(nullptr);
    }

    json MTypeLanguageServer::handleDefinition(const json& params)
    {
        const auto location = definitionHandler_->handleDefinition(documentUri(params), position(params));
        return location ? location->toJson() : json(nullptr);
    }

    json MTypeLanguageServer::handleReferences(const json& params)
    {
        const bool includeDeclaration = decode([&]() {
            return params.contains("context") && params.at("context").value("includeDeclaration", false);
        });
        return toJsonArray(referencesHandler_->handleReferences(
            documentUri(params), position(params), includeDeclaration, cancellation()));
    }

    json MTypeLanguageServer::handleCodeLens(const json& params)
    {
        return toJsonArray(codeLensHandler_->handleCodeLens(documentUri(params)));
    }

    json MTypeLanguageServer::handleSemanticTokensFull(const json& params)
    {
        return semanticTokensHandler_->handleSemanticTokensFull(documentUri(params)).toJson();
    }

    json MTypeLanguageServer::handleInlayHint(const json& params)
    {
        return toJsonArray(inlayHintHandler_->handleInlayHint(documentUri(params), range(params)));
    }

    json MTypeLanguageServer::handleDocumentSymbol(const json& params)
    {
        return toJsonArray(documentSymbolHandler_->handleDocumentSymbol(documentUri(params)));
    }

    // A flat SymbolInformation[] of top-level declarations. A missing or empty
    // query returns every symbol, sorted and capped at 256 (MYT-447);
    // otherwise `query` is a case-insensitive name prefix.
    json MTypeLanguageServer::handleWorkspaceSymbol(const json& params)
    {
        std::string query;
        if (params.contains("query") && params.at("query").is_string())
        {
            query = params.at("query").get<std::string>();
        }
        return toJsonArray(workspaceSymbolHandler_->handleWorkspaceSymbol(query));
    }
} // namespace mtype::lsp
