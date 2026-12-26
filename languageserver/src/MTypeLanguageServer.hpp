#pragma once

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iosfwd>
#include <memory>
#include <mutex>
#include <optional>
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
#include "protocol/CancellationToken.hpp"
#include "protocol/MessageQueue.hpp"
#include "protocol/MessageReader.hpp"
#include "utils/JsonRpc.hpp"
#include "utils/LSPTypes.hpp"
#include "utils/ProjectConfigProvider.hpp"
#include "../../mType/util/StackSizedThread.hpp"

namespace mtype::lsp {

class MTypeLanguageServer {
public:
    // MYT-668 — the LSP transport. main passes stdin and stdout, tests pass
    // string streams; both must outlive the server. `patience` is how long the
    // requests before the end of the input may still take (MessageQueue).
    MTypeLanguageServer(std::istream& in, std::ostream& out,
                        std::chrono::milliseconds patience = std::chrono::seconds(1));
    ~MTypeLanguageServer();

    // Returns the request's result; to answer with an error, throws.
    using RequestHandler = std::function<json(const json& params)>;
    using NotificationHandler = std::function<void(const json& params)>;

    // Adds or replaces the handler of `method`.
    void onRequest(const std::string& method, RequestHandler handler);
    void onNotification(const std::string& method, NotificationHandler handler);

    // Serves messages until `exit` or the end of the input. The process exit
    // code: 0 after a `shutdown` request, else 1, as LSP asks.
    // Handles one message at a time, in the order they came; only cancelling a
    // request does not wait for the ones before it (MYT-756).
    int run();

    // That of the request being handled. A handler that may take long passes it
    // on to its loops.
    const CancellationToken& cancellation() const { return request_ ? *request_ : CancellationToken::none(); }

private:
    enum class State { Uninitialized, Running, ShutDown };
    // LSP MessageType.
    enum class LogLevel { Error = 1, Warning = 2 };

    void registerRequestHandlers();
    void registerNotificationHandlers();

    // MYT-667 — every request gets exactly one reply: its handler's result, or
    // an error when the handler throws. A notification that throws is logged.
    void handleMessages();
    void handleMessage(const json& message);
    void dispatchRequest(const json& id, const std::string& method, const json& params);
    void dispatchNotification(const std::string& method, const json& params);
    json callRequestHandler(const std::string& method, const json& params);

    // LSP method handlers
    json handleInitialize(const json& params);
    json handleShutdown(const json& params);
    void openWorkspace(const std::string& workspaceRoot);
    // Documents and files — MTypeLanguageServer_Documents.cpp.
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
    void refreshDocument(const std::string& uri);
    // MYT-756 — an edit also changes what is wrong in the open documents that
    // import the file. They follow when the client has been quiet for a moment,
    // one at a time, so that a message waits for one parse at most.
    void scheduleImporterRefresh();
    void refreshNextImporter();
    // Reading features — MTypeLanguageServer_Features.cpp.
    json handleCompletion(const json& params);
    json handleCompletionItemResolve(const json& params);
    json handleHover(const json& params);
    json handleDefinition(const json& params);
    json handleReferences(const json& params);
    json handleCodeLens(const json& params);
    json handleSemanticTokensFull(const json& params);
    json handleInlayHint(const json& params);
    json handleDocumentSymbol(const json& params);
    json handleWorkspaceSymbol(const json& params);
    // Editing features — MTypeLanguageServer_Editing.cpp.
    json handleSignatureHelp(const json& params);
    json handleCodeAction(const json& params);
    json handleFormatting(const json& params);
    json handlePrepareRename(const json& params);
    json handleRename(const json& params);
    // Hierarchies — MTypeLanguageServer_Navigation.cpp.
    // MYT-299 — Call hierarchy: prepare resolves the cursor to a callable
    // CallHierarchyItem; incomingCalls / outgoingCalls round-trip through
    // its opaque `data` blob to walk the call graph (direct syntactic
    // calls only, no dynamic dispatch).
    json handlePrepareCallHierarchy(const json& params);
    json handleCallHierarchyIncomingCalls(const json& params);
    json handleCallHierarchyOutgoingCalls(const json& params);
    // MYT-433 / MYT-435
    json handleImplementation(const json& params);
    json handlePrepareTypeHierarchy(const json& params);
    json handleTypeHierarchySupertypes(const json& params);
    json handleTypeHierarchySubtypes(const json& params);

    void publishDiagnostics(const std::string& uri, const std::vector<Diagnostic>& diagnostics);
    // To stderr and, once initialized, to the client as window/logMessage.
    void logMessage(LogLevel level, const std::string& message);
    // For the exception being handled: that `what` failed.
    void logCurrentFailure(const std::string& what);
    void send(const std::string& message);

    std::shared_ptr<MessageReader> reader_;
    const std::chrono::milliseconds patience_;
    std::shared_ptr<const CancellationToken> request_;  // null outside of a request
    std::ostream& out_;
    State state_ = State::Uninitialized;
    std::optional<std::chrono::steady_clock::time_point> importerRefreshDue_;
    std::unordered_map<std::string, RequestHandler> requestHandlers_;
    std::unordered_map<std::string, NotificationHandler> notificationHandlers_;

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
    // doesn't block the LSP handshake. Made in the constructor, never null.
    std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex_;
    util::StackSizedThread workspaceScan_;

    // For the threads that parse. The deepest source the parser accepts needs
    // under 1 MB in a release build and several times that in a debug one;
    // the memory is reserved, not used, until a source needs it.
    static constexpr std::size_t kIndexStackBytes = 8 * 1024 * 1024;

    // Debouncer for per-keystroke reindex requests. The reindex itself is
    // moderately expensive (full lex+parse), and VS Code sends one change
    // event per keystroke for full-document sync. The debouncer holds a
    // monotonic version per URI; each scheduled task wakes after the idle
    // window and only runs reindex if its captured version is still the
    // latest. Detached so it doesn't block message processing; the
    // destructor cancels the waiting tasks and waits for a running one.
    struct ReindexDebouncer
    {
        std::mutex mutex;
        std::condition_variable changed;  // `stopping` was set, or a task ended
        std::unordered_map<std::string, std::uint64_t> versions;
        std::size_t tasks = 0;            // threads that have not ended yet
        bool stopping = false;
    };
    std::shared_ptr<ReindexDebouncer> reindexDebouncer_;

    // Ends the reindex tasks and the workspace scan. They use process-wide
    // state (the lexer's SourceFileCache), so one that still ran while main()
    // returned would crash the process.
    void stopBackgroundWork();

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
