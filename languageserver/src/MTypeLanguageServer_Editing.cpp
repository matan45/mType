#include "MTypeLanguageServer.hpp"
#include "protocol/RequestParams.hpp"
#include "utils/JsonArray.hpp"

// Request bodies for the editing features: signature help (MYT-431), code
// actions (MYT-442), formatting and rename. Split from
// MTypeLanguageServer.cpp, which keeps the routing.

namespace mtype::lsp
{
    using namespace RequestParams;

    namespace
    {
        // MYT-431 — the retrigger context: on a retrigger the client sends the
        // help it is showing; its active signature's label is the overload the
        // user picked (Up / Down), which the handler keeps while it still fits.
        SignatureHelpRequest signatureHelpRequestOf(const json& params)
        {
            SignatureHelpRequest request;
            if (!params.contains("context") || !params["context"].is_object()) return request;
            const json& context = params["context"];
            request.isRetrigger = context.value("isRetrigger", false);
            if (!context.contains("activeSignatureHelp") || !context["activeSignatureHelp"].is_object()) {
                return request;
            }
            const json& active = context["activeSignatureHelp"];
            if (!active.contains("signatures") || !active["signatures"].is_array()) return request;
            const json& signatures = active["signatures"];
            const int index = active.contains("activeSignature") && active["activeSignature"].is_number_integer()
                ? active["activeSignature"].get<int>() : 0;
            if (index < 0 || static_cast<std::size_t>(index) >= signatures.size()) return request;
            const json& signature = signatures[static_cast<std::size_t>(index)];
            if (signature.is_object() && signature.contains("label") && signature["label"].is_string()) {
                request.activeLabel = signature["label"].get<std::string>();
            }
            return request;
        }

        // The diagnostics at the cursor; the server matches each action to
        // one through its `data` blob and `code`.
        std::vector<Diagnostic> contextDiagnostics(const json& context)
        {
            if (!context.contains("diagnostics") || !context.at("diagnostics").is_array()) return {};
            return context.at("diagnostics").get<std::vector<Diagnostic>>();
        }

        // MYT-442 — `context.only` asks for some kinds alone, e.g. the editor's
        // Organize Imports command sends ["source.organizeImports"].
        std::vector<std::string> contextOnly(const json& context)
        {
            std::vector<std::string> only;
            if (!context.contains("only") || !context.at("only").is_array()) return only;
            for (const auto& kind : context.at("only"))
            {
                if (kind.is_string()) only.push_back(kind.get<std::string>());
            }
            return only;
        }

        FormattingOptions formattingOptionsOf(const json& params)
        {
            FormattingOptions options;
            if (!params.contains("options")) return options;
            const json& given = params.at("options");
            options.tabSize = given.value("tabSize", options.tabSize);
            options.insertSpaces = given.value("insertSpaces", options.insertSpaces);
            options.trimTrailingWhitespace = given.value("trimTrailingWhitespace", options.trimTrailingWhitespace);
            options.insertFinalNewline = given.value("insertFinalNewline", options.insertFinalNewline);
            return options;
        }
    }

    json MTypeLanguageServer::handleSignatureHelp(const json& params)
    {
        const auto request = decode([&]() { return signatureHelpRequestOf(params); });
        const auto help = signatureHelpHandler_->handleSignatureHelp(documentUri(params), position(params), request);
        return help ? help->toJson() : json(nullptr);
    }

    json MTypeLanguageServer::handleCodeAction(const json& params)
    {
        const json context = params.contains("context") ? params.at("context") : json::object();
        const auto diagnostics = decode([&]() { return contextDiagnostics(context); });
        return toJsonArray(codeActionHandler_->handleCodeAction(
            documentUri(params), range(params), diagnostics, contextOnly(context)));
    }

    json MTypeLanguageServer::handleFormatting(const json& params)
    {
        const std::string uri = documentUri(params);
        const FormattingOptions options = decode([&]() { return formattingOptionsOf(params); });

        const auto doc = documentManager_->getDocument(uri);
        if (!doc) return json::array();
        return toJsonArray(formattingHandler_->formatDocument(doc->content, options));
    }

    // The span of the identifier to rename. When the cursor isn't on a
    // renameable symbol the error's message says why; LSP also allows null
    // there, but then the client can't show a reason.
    json MTypeLanguageServer::handlePrepareRename(const json& params)
    {
        const auto result = renameHandler_->prepareRename(documentUri(params), position(params), cancellation());
        if (!result.ok) throw RequestRefused(result.error);
        return result.range;
    }

    // A WorkspaceEdit whose `changes` map is grouped by URI. Each edit's range
    // comes from the lexer's token stream, so comments, string literals, import
    // paths and other non-identifier text are never touched.
    json MTypeLanguageServer::handleRename(const json& params)
    {
        const auto newName = decode([&]() { return params.value("newName", std::string()); });
        const auto result = renameHandler_->rename(documentUri(params), position(params), newName, cancellation());
        if (!result.ok) throw RequestRefused(result.error);
        return result.edit.toJson();
    }
} // namespace mtype::lsp
