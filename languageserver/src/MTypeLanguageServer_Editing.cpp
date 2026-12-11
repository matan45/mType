#include "MTypeLanguageServer.hpp"

// Request bodies for the editing features whose requests carry a context
// beyond the position: signature help (MYT-431) and code actions (MYT-442).
// Split from MTypeLanguageServer.cpp, which keeps the routing.

namespace mtype::lsp
{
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
    }

    void MTypeLanguageServer::handleSignatureHelp(const json& id, const json& params)
    {
        try {
            std::string uri = params["textDocument"]["uri"];
            Position position = params["position"];

            auto help = signatureHelpHandler_->handleSignatureHelp(uri, position, signatureHelpRequestOf(params));
            sendResponse(id, help ? help->toJson() : json(nullptr));
        } catch (const std::exception&) {
            sendResponse(id, nullptr);
        }
    }

    void MTypeLanguageServer::handleCodeAction(const json& id, const json& params)
    {
        std::string uri = params["textDocument"]["uri"];
        Range range = params["range"];

        // Parse the context.diagnostics list. VS Code sends every diagnostic
        // attached to the cursor range here so the server can match each
        // action to a specific diagnostic via the `data` blob and the
        // `code` field. Previously this list was silently dropped.
        std::vector<Diagnostic> diagnostics;
        if (params.contains("context") && params["context"].contains("diagnostics"))
        {
            const auto& diagsJson = params["context"]["diagnostics"];
            if (diagsJson.is_array())
            {
                for (const auto& diagJson : diagsJson)
                {
                    diagnostics.push_back(diagJson.get<Diagnostic>());
                }
            }
        }

        // MYT-442 — `context.only` asks for some kinds alone, e.g. the editor's
        // Organize Imports command sends ["source.organizeImports"].
        std::vector<std::string> only;
        if (params.contains("context") && params["context"].contains("only")
            && params["context"]["only"].is_array())
        {
            for (const auto& kind : params["context"]["only"])
            {
                if (kind.is_string()) only.push_back(kind.get<std::string>());
            }
        }

        auto actions = codeActionHandler_->handleCodeAction(uri, range, diagnostics, only);

        json result = json::array();
        for (const auto& action : actions)
        {
            result.push_back(action.toJson());
        }

        sendResponse(id, result);
    }
}
