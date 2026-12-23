#include "MTypeLanguageServer.hpp"
#include "protocol/RpcError.hpp"
#include "protocol/ServerCapabilities.hpp"
#include "utils/JsonArray.hpp"
#include "utils/UriUtils.hpp"
#include "version/Version.hpp"
#include <exception>
#include <future>
#include <iostream>
#include <utility>

namespace mtype::lsp
{
    namespace
    {
        // Far above any LSP message; parsing is iterative, but copying and
        // destroying a json value is not.
        constexpr int MAX_JSON_DEPTH = 256;

        // Why a handler failed, and whether that is worth a log line.
        struct Failure
        {
            int code;
            std::string message;
            bool logged;
        };

        // For the exception being handled. Anything that isn't an RpcError is
        // the server's own fault, a json exception included.
        Failure currentFailure()
        {
            try
            {
                throw;
            }
            catch (const RequestRefused& e)
            {
                return {e.code(), e.what(), false};
            }
            catch (const RpcError& e)
            {
                return {e.code(), e.what(), e.code() == ErrorCode::InvalidParams};
            }
            catch (const std::exception& e)
            {
                return {ErrorCode::InternalError, e.what(), true};
            }
            catch (...)
            {
                return {ErrorCode::InternalError, "unknown exception", true};
            }
        }

        json parseMessage(const std::string& content)
        {
            const auto limitDepth = [](int depth, json::parse_event_t, json&) {
                if (depth > MAX_JSON_DEPTH) throw RpcError(ErrorCode::ParseError, "message nested too deeply");
                return true;
            };
            try
            {
                return json::parse(content, limitDepth);
            }
            catch (const json::parse_error& e)
            {
                throw RpcError(ErrorCode::ParseError, e.what());
            }
        }

        bool isValidId(const json& id)
        {
            return id.is_string() || id.is_number_integer();
        }
    }

    MTypeLanguageServer::MTypeLanguageServer(std::istream& in, std::ostream& out)
        : reader_(in), out_(out)
    {
        documentManager_ = std::make_unique<DocumentManager>();
        // workspace symbol index, populated lazily during
        // handleInitialize once we know the workspace root.
        workspaceIndex_ = std::make_shared<analysis::WorkspaceSymbolIndex>();
        reindexDebouncer_ = std::make_shared<ReindexDebouncer>();

        // completion handler shares the same workspace symbol index as
        // the code-action handler so the auto-import completion branch
        // and the missing-import quick fix see the same symbol pool.
        completionHandler_ = std::make_unique<CompletionHandler>(
            documentManager_.get(), workspaceIndex_);
        diagnosticsHandler_ = std::make_unique<DiagnosticsHandler>(documentManager_.get());
        hoverHandler_ = std::make_unique<HoverHandler>(documentManager_.get());
        definitionHandler_ = std::make_unique<DefinitionHandler>(documentManager_.get());
        codeActionHandler_ = std::make_unique<CodeActionHandler>(
            documentManager_.get(), workspaceIndex_);
        codeLensHandler_ = std::make_unique<CodeLensHandler>(documentManager_.get());
        formattingHandler_ = std::make_unique<FormattingHandler>();
        referencesHandler_ = std::make_unique<ReferencesHandler>(
            documentManager_.get(), workspaceIndex_);
        // rename walks every open document via documentManager_; it
        // does not consult the workspace index because the index only
        // tracks files that *declare* top-level symbols, missing files
        // that only *use* the symbol being renamed.
        renameHandler_ = std::make_unique<RenameHandler>(
            documentManager_.get());
        signatureHelpHandler_ = std::make_unique<SignatureHelpHandler>(documentManager_.get());
        semanticTokensHandler_ = std::make_unique<SemanticTokensHandler>(documentManager_.get());
        inlayHintHandler_ = std::make_unique<InlayHintHandler>(documentManager_.get());
        documentSymbolHandler_ = std::make_unique<DocumentSymbolHandler>(documentManager_.get());
        // workspace/symbol shares the same workspace index populated
        // at initialise so cross-file symbol search sees the same pool
        // as completion, references, and rename.
        workspaceSymbolHandler_ = std::make_unique<WorkspaceSymbolHandler>(workspaceIndex_);
        // call hierarchy provider. Shares workspaceIndex_ for future
        // cross-file extensions; v1 scans only DocumentManager's open
        // documents.
        callHierarchyHandler_ = std::make_unique<CallHierarchyHandler>(
            documentManager_.get(), workspaceIndex_);
        // MYT-433 / MYT-435 — implementation and type hierarchy read the
        // workspace type graph, so closed files count too.
        implementationHandler_ = std::make_unique<ImplementationHandler>(
            documentManager_.get(), workspaceIndex_);
        typeHierarchyHandler_ = std::make_unique<TypeHierarchyHandler>(
            documentManager_.get(), workspaceIndex_);

        // Set up diagnostics publisher
        diagnosticsHandler_->setPublisher(
            [this](const std::string& uri, const std::vector<Diagnostic>& diags)
            {
                publishDiagnostics(uri, diags);
            }
        );

        registerRequestHandlers();
        registerNotificationHandlers();
    }

    MTypeLanguageServer::~MTypeLanguageServer()
    {
        stopBackgroundWork();
    }

    void MTypeLanguageServer::onRequest(const std::string& method, RequestHandler handler)
    {
        requestHandlers_[method] = std::move(handler);
    }

    void MTypeLanguageServer::onNotification(const std::string& method, NotificationHandler handler)
    {
        notificationHandlers_[method] = std::move(handler);
    }

    void MTypeLanguageServer::registerRequestHandlers()
    {
        const auto route = [this](const char* method, json (MTypeLanguageServer::*handler)(const json&)) {
            onRequest(method, [this, handler](const json& params) { return (this->*handler)(params); });
        };
        using Server = MTypeLanguageServer;
        route("initialize", &Server::handleInitialize);
        route("shutdown", &Server::handleShutdown);
        route("textDocument/completion", &Server::handleCompletion);
        route("completionItem/resolve", &Server::handleCompletionItemResolve);
        route("textDocument/hover", &Server::handleHover);
        route("textDocument/definition", &Server::handleDefinition);
        route("textDocument/codeAction", &Server::handleCodeAction);
        route("textDocument/codeLens", &Server::handleCodeLens);
        route("textDocument/formatting", &Server::handleFormatting);
        route("textDocument/references", &Server::handleReferences);
        route("textDocument/prepareRename", &Server::handlePrepareRename);
        route("textDocument/rename", &Server::handleRename);
        route("textDocument/signatureHelp", &Server::handleSignatureHelp);
        route("textDocument/semanticTokens/full", &Server::handleSemanticTokensFull);
        route("textDocument/inlayHint", &Server::handleInlayHint);
        route("textDocument/documentSymbol", &Server::handleDocumentSymbol);
        route("workspace/symbol", &Server::handleWorkspaceSymbol);
        route("textDocument/prepareCallHierarchy", &Server::handlePrepareCallHierarchy);
        route("callHierarchy/incomingCalls", &Server::handleCallHierarchyIncomingCalls);
        route("callHierarchy/outgoingCalls", &Server::handleCallHierarchyOutgoingCalls);
        route("textDocument/implementation", &Server::handleImplementation);
        route("textDocument/prepareTypeHierarchy", &Server::handlePrepareTypeHierarchy);
        route("typeHierarchy/supertypes", &Server::handleTypeHierarchySupertypes);
        route("typeHierarchy/subtypes", &Server::handleTypeHierarchySubtypes);
    }

    void MTypeLanguageServer::registerNotificationHandlers()
    {
        const auto route = [this](const char* method, void (MTypeLanguageServer::*handler)(const json&)) {
            onNotification(method, [this, handler](const json& params) { (this->*handler)(params); });
        };
        using Server = MTypeLanguageServer;
        route("textDocument/didOpen", &Server::handleDidOpenTextDocument);
        route("textDocument/didChange", &Server::handleDidChangeTextDocument);
        route("textDocument/didClose", &Server::handleDidCloseTextDocument);
        route("workspace/didChangeWatchedFiles", &Server::handleDidChangeWatchedFiles);
    }

    int MTypeLanguageServer::run()
    {
        while (!shouldExit_)
        {
            const MessageFrame frame = reader_.read();
            if (frame.status == MessageFrame::Status::EndOfStream) break;
            try
            {
                if (frame.status == MessageFrame::Status::Malformed)
                {
                    throw RpcError(ErrorCode::ParseError, frame.content);
                }
                handleMessage(frame.content);
            }
            catch (...)
            {
                // Not a request that can be named, so the reply's id is null.
                const Failure failure = currentFailure();
                send(JsonRpc::createError(nullptr, failure.code, failure.message));
                logMessage(LogLevel::Warning, "bad message: " + failure.message);
            }
        }
        return state_ == State::ShutDown ? 0 : 1;
    }

    void MTypeLanguageServer::handleMessage(const std::string& content)
    {
        const json message = parseMessage(content);
        if (!message.is_object())
        {
            // LSP has no batches.
            throw RpcError(ErrorCode::InvalidRequest, "a message must be an object");
        }
        const bool hasId = message.contains("id");
        const bool hasMethod = message.contains("method");
        // The client's answer to a request of ours; we send none.
        if (!hasMethod && hasId && (message.contains("result") || message.contains("error"))) return;

        if (hasId && !isValidId(message.at("id")))
        {
            throw RpcError(ErrorCode::InvalidRequest, "id must be a string or an integer");
        }
        if (!hasMethod || !message.at("method").is_string())
        {
            const json id = hasId ? message.at("id") : json(nullptr);
            send(JsonRpc::createError(id, ErrorCode::InvalidRequest, "method must be a string"));
            return;
        }

        const std::string method = message.at("method").get<std::string>();
        const json params = message.contains("params") ? message.at("params") : json::object();
        if (hasId)
        {
            dispatchRequest(message.at("id"), method, params);
        }
        else
        {
            dispatchNotification(method, params);
        }
    }

    void MTypeLanguageServer::dispatchRequest(const json& id, const std::string& method, const json& params)
    {
        std::string reply;
        Failure failure{0, "", false};
        try
        {
            reply = JsonRpc::createResponse(id, callRequestHandler(method, params));
        }
        catch (...)
        {
            failure = currentFailure();
            reply = JsonRpc::createError(id, failure.code, failure.message);
        }
        send(reply);
        if (failure.logged)
        {
            logMessage(failure.code == ErrorCode::InternalError ? LogLevel::Error : LogLevel::Warning,
                method + " failed: " + failure.message);
        }
    }

    json MTypeLanguageServer::callRequestHandler(const std::string& method, const json& params)
    {
        if (state_ == State::ShutDown)
        {
            throw RpcError(ErrorCode::InvalidRequest, "the server is shut down");
        }
        if (state_ == State::Uninitialized && method != "initialize")
        {
            throw RpcError(ErrorCode::ServerNotInitialized, "the server is not initialized");
        }
        const auto handler = requestHandlers_.find(method);
        if (handler == requestHandlers_.end())
        {
            throw RpcError(ErrorCode::MethodNotFound, "Method not found: " + method);
        }
        return handler->second(params);
    }

    void MTypeLanguageServer::dispatchNotification(const std::string& method, const json& params)
    {
        if (method == "exit")
        {
            shouldExit_ = true;
            return;
        }
        // Only `exit` counts outside a session. Unknown notifications
        // (`initialized`, `$/cancelRequest`, ...) are ignored.
        const auto handler = notificationHandlers_.find(method);
        if (state_ != State::Running || handler == notificationHandlers_.end()) return;
        try
        {
            handler->second(params);
        }
        catch (...)
        {
            const Failure failure = currentFailure();
            logMessage(failure.code == ErrorCode::InternalError ? LogLevel::Error : LogLevel::Warning,
                method + " failed: " + failure.message);
        }
    }

    json MTypeLanguageServer::handleInitialize(const json& params)
    {
        if (state_ != State::Uninitialized)
        {
            throw RpcError(ErrorCode::InvalidRequest, "the server is already initialized");
        }
        projectConfig_ = std::make_shared<ProjectConfigProvider>();
        if (params.contains("rootUri") && params.at("rootUri").is_string())
        {
            openWorkspace(UriUtils::uriToFilePath(params.at("rootUri").get<std::string>()));
        }
        else if (params.contains("rootPath") && params.at("rootPath").is_string())
        {
            openWorkspace(params.at("rootPath").get<std::string>());
        }

        // Share project config with handlers
        diagnosticsHandler_->setProjectConfig(projectConfig_);
        documentManager_->setProjectConfig(projectConfig_);
        codeActionHandler_->setProjectConfig(projectConfig_);
        // Path-completion needs the alias map to surface `@pkg`
        // suggestions when the user types `@` inside an import string.
        completionHandler_->setProjectConfig(projectConfig_);

        state_ = State::Running;
        return {
            {"capabilities", serverCapabilities()},
            {
                "serverInfo", {
                    {"name", "mType Language Server"},
                    {"version", mType::version::getVersionString()}
                }
            }
        };
    }

    void MTypeLanguageServer::openWorkspace(const std::string& workspaceRoot)
    {
        if (workspaceRoot.empty()) return;

        projectConfig_->loadFromWorkspace(workspaceRoot);

        // Kick off the initial workspace symbol scan in a background
        // thread. The future is shared with the index so request
        // handlers (the missing-import quick fix and the auto-import
        // completion branch) can short-block early requests via
        // WorkspaceSymbolIndex::waitForReady().
        auto idx = workspaceIndex_;
        std::string root = workspaceRoot;
        auto scan = std::make_shared<std::packaged_task<void()>>([idx, root]() {
            idx->buildFromWorkspace(root);
        });
        workspaceIndex_->setReadyFuture(scan->get_future().share());
        workspaceScan_ = util::StackSizedThread(kIndexStackBytes, [scan]() { (*scan)(); });
    }

    json MTypeLanguageServer::handleShutdown(const json&)
    {
        state_ = State::ShutDown;
        return nullptr;
    }

    void MTypeLanguageServer::publishDiagnostics(const std::string& uri, const std::vector<Diagnostic>& diagnostics)
    {
        send(JsonRpc::createNotification("textDocument/publishDiagnostics", {
            {"uri", uri},
            {"diagnostics", toJsonArray(diagnostics)}
        }));
    }

    void MTypeLanguageServer::logMessage(LogLevel level, const std::string& message)
    {
        std::cerr << "[mtype-lsp] " << message << "\n";
        // Before the initialize response the client accepts no notifications.
        if (state_ == State::Uninitialized) return;
        send(JsonRpc::createNotification("window/logMessage", {
            {"type", static_cast<int>(level)},
            {"message", "[mtype-lsp] " + message}
        }));
    }

    void MTypeLanguageServer::send(const std::string& message)
    {
        JsonRpc::writeMessage(out_, message);
    }
} // namespace mtype::lsp
