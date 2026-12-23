#pragma once

#include <cstdint>
#include <functional>
#include <future>
#include <iosfwd>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include "DocumentManager.hpp"
#include "handlers/CompletionHandler.hpp"
#include "handlers/DiagnosticsHandler.hpp"
#include "handlers/HoverHandler.hpp"
#include "handlers/DefinitionHandler.hpp"
#include "handlers/CodeActionHandler.hpp"
#include "handlers/CodeLensHandler.hpp"
#include "handlers/FormattingHandler.hpp"
#include "handlers/ReferencesHandler.hpp"
#include "handlers/InlayHintHandler.hpp"
#include "handlers/DocumentSymbolHandler.hpp"
#include "handlers/WorkspaceSymbolHandler.hpp"
#include "handlers/RenameHandler.hpp"
#include "handlers/SignatureHelpHandler.hpp"
#include "handlers/SemanticTokensHandler.hpp"
#include "handlers/CallHierarchyHandler.hpp"
#include "handlers/ImplementationHandler.hpp"
#include "handlers/TypeHierarchyHandler.hpp"
#include "analysis/WorkspaceSymbolIndex.hpp"
#include "utils/JsonRpc.hpp"
#include "utils/LSPTypes.hpp"
#include "utils/ProjectConfigProvider.hpp"

namespace mtype::lsp {

class MTypeLanguageServer {
public:
    // MYT-668 — the LSP transport. main passes stdin and stdout, tests pass
    // string streams; both must outlive the server.
    MTypeLanguageServer(std::istream& in, std::ostream& out);
    ~MTypeLanguageServer();

    // Serves messages until `exit` or the end of the input; the process exit code.
    int run();

private:
    void handleMessage(const json& message);
    void handleRequest(const json& id, const std::string& method, const json& params);
    void handleNotification(const std::string& method, const json& params);

    // LSP method handlers
    void handleInitialize(const json& id, const json& params);
    void handleShutdown(const json& id);
    void handleDidOpenTextDocument(const json& params);
    void handleDidChangeTextDocument(const json& params);
    void handleDidCloseTextDocument(const json& params);
    // MYT-309 — re-merge mt_modules aliases and refresh open-doc diagnostics
    // when `mtpkg.json` files appear/disappear under mt_modules/.
    void handleDidChangeWatchedFiles(const json& params);
    // One `.mt` watched-file event (type 1 created, 2 changed, 3 deleted):
    // drops the stale parsed import and updates the workspace index.
    void applyMtFileChange(const std::string& uri, int type);
    // Re-parse every open document and republish its diagnostics, after the
    // imports they see changed (a file on disk, or a closed unsaved buffer).
    void refreshOpenDocuments();
    void handleCompletion(const json& id, const json& params);
    void handleCompletionItemResolve(const json& id, const json& params);
    void handleHover(const json& id, const json& params);
    void handleDefinition(const json& id, const json& params);
    void handleCodeAction(const json& id, const json& params);
    void handleCodeLens(const json& id, const json& params);
    void handleFormatting(const json& id, const json& params);
    void handleReferences(const json& id, const json& params);
    void handlePrepareRename(const json& id, const json& params);
    void handleRename(const json& id, const json& params);
    void handleSignatureHelp(const json& id, const json& params);
    void handleSemanticTokensFull(const json& id, const json& params);
    void handleInlayHint(const json& id, const json& params);
    void handleDocumentSymbol(const json& id, const json& params);
    void handleWorkspaceSymbol(const json& id, const json& params);
    // MYT-299 — Call hierarchy: prepare resolves the cursor to a callable
    // CallHierarchyItem; incomingCalls / outgoingCalls round-trip through
    // its opaque `data` blob to walk the call graph (direct syntactic
    // calls only, no dynamic dispatch).
    void handlePrepareCallHierarchy(const json& id, const json& params);
    void handleCallHierarchyIncomingCalls(const json& id, const json& params);
    void handleCallHierarchyOutgoingCalls(const json& id, const json& params);
    // MYT-433 / MYT-435 — MTypeLanguageServer_Navigation.cpp.
    void handleImplementation(const json& id, const json& params);
    void handlePrepareTypeHierarchy(const json& id, const json& params);
    void handleTypeHierarchySupertypes(const json& id, const json& params);
    void handleTypeHierarchySubtypes(const json& id, const json& params);

    // Utility methods
    void sendResponse(const json& id, const json& result);
    void sendError(const json& id, int code, const std::string& message);
    void publishDiagnostics(const std::string& uri, const std::vector<Diagnostic>& diagnostics);
    void logMessage(const std::string& message);

    void send(const std::string& message);

    std::istream& in_;
    std::ostream& out_;

    // Components
    std::unique_ptr<DocumentManager> documentManager_;
    std::unique_ptr<CompletionHandler> completionHandler_;
    std::unique_ptr<DiagnosticsHandler> diagnosticsHandler_;
    std::unique_ptr<HoverHandler> hoverHandler_;
    std::unique_ptr<DefinitionHandler> definitionHandler_;
    std::unique_ptr<CodeActionHandler> codeActionHandler_;
    std::unique_ptr<CodeLensHandler> codeLensHandler_;
    std::unique_ptr<FormattingHandler> formattingHandler_;
    std::unique_ptr<ReferencesHandler> referencesHandler_;
    std::unique_ptr<RenameHandler> renameHandler_;
    std::unique_ptr<SignatureHelpHandler> signatureHelpHandler_;
    std::unique_ptr<SemanticTokensHandler> semanticTokensHandler_;
    std::unique_ptr<InlayHintHandler> inlayHintHandler_;
    std::unique_ptr<DocumentSymbolHandler> documentSymbolHandler_;
    std::unique_ptr<WorkspaceSymbolHandler> workspaceSymbolHandler_;
    std::unique_ptr<CallHierarchyHandler> callHierarchyHandler_;
    std::unique_ptr<ImplementationHandler> implementationHandler_;
    std::unique_ptr<TypeHierarchyHandler> typeHierarchyHandler_;
    std::shared_ptr<ProjectConfigProvider> projectConfig_;

    // MYT-47 — workspace-wide symbol index used by the missing-import
    // quick fix. Built off-thread at initialise so a large workspace
    // doesn't block the LSP handshake.
    std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex_;
    std::shared_future<void> workspaceIndexReady_;

    // Debouncer for per-keystroke reindex requests. The reindex itself is
    // moderately expensive (full lex+parse), and VS Code sends one change
    // event per keystroke for full-document sync. The debouncer holds a
    // monotonic version per URI; each scheduled task wakes after the idle
    // window and only runs reindex if its captured version is still the
    // latest. Detached so it doesn't block message processing; held by
    // shared_ptr so in-flight tasks survive LSP destruction without
    // touching `this`.
    struct ReindexDebouncer
    {
        std::mutex mutex;
        std::unordered_map<std::string, std::uint64_t> versions;
    };
    std::shared_ptr<ReindexDebouncer> reindexDebouncer_;

    // Run `work` against the workspace index once `uri` has been quiet for
    // the debounce window. A newer call for the same URI supersedes any task
    // still waiting, so the last request wins (e.g. a close cancels a queued
    // reindex of the unsaved buffer). The version check and `work` run under
    // the debouncer mutex together, so a superseding call either cancels the
    // task or waits for it to finish (MYT-426).
    void scheduleDebounced(const std::string& uri,
                           std::function<void(analysis::WorkspaceSymbolIndex&)> work);

    // Supersede any task still waiting for `uri` without queuing a new one.
    // didOpen calls it so a revert queued by a just-preceding didClose
    // can't overwrite the reopened buffer (MYT-432).
    void cancelDebounced(const std::string& uri);

    bool shouldExit_ = false;
};

} // namespace mtype::lsp
