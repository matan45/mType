#include "MTypeLanguageServer.hpp"
#include "protocol/RpcError.hpp"
#include "protocol/ServerCapabilities.hpp"
#include "protocol/WireColumns.hpp"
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

        bool isValidId(const json& id)
        {
            return id.is_string() || id.is_number_integer();
        }
    }

    MTypeLanguageServer::MTypeLanguageServer(std::istream& in, std::ostream& out, std::chrono::milliseconds patience)
        : reader_(std::make_shared<MessageReader>(in)), patience_(patience), out_(out)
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
        renameHandler_ = std::make_unique<RenameHandler>(
            documentManager_.get(), workspaceIndex_);
        signatureHelpHandler_ = std::make_unique<SignatureHelpHandler>(documentManager_.get());
        semanticTokensHandler_ = std::make_unique<SemanticTokensHandler>(documentManager_.get());
        inlayHintHandler_ = std::make_unique<InlayHintHandler>(documentManager_.get());
        documentSymbolHandler_ = std::make_unique<DocumentSymbolHandler>(documentManager_.get());
        // workspace/symbol shares the same workspace index populated
        // at initialise so cross-file symbol search sees the same pool
        // as completion, references, and rename.
        workspaceSymbolHandler_ = std::make_unique<WorkspaceSymbolHandler>(workspaceIndex_);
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
        if (!shouldExit_) handleMessages();
        return state_ == State::ShutDown ? 0 : 1;
    }

    void MTypeLanguageServer::handleMessages()
    {
        MessageQueue messages(reader_, patience_);
        while (!shouldExit_)
        {
            if (importerRefreshDue_ && !messages.waitUntil(*importerRefreshDue_))
            {
                refreshNextImporter();
                continue;
            }
            const auto message = messages.next();
            if (!message) return;
            try
            {
                if (message->failure) std::rethrow_exception(message->failure);
                request_ = message->cancellation;
                handleMessage(message->body);
            }
            catch (...)
            {
                // Not a request that can be named, so the reply's id is null.
                const Failure failure = currentFailure();
                send(JsonRpc::createError(nullptr, failure.code, failure.message));
                logMessage(LogLevel::Warning, "bad message: " + failure.message);
            }
        }
    }

    void MTypeLanguageServer::handleMessage(const json& message)
    {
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
        cancellation().throwIfCancelled();  // while it waited for an earlier one
        const auto handler = requestHandlers_.find(method);
        if (handler == requestHandlers_.end())
        {
            throw RpcError(ErrorCode::MethodNotFound, "Method not found: " + method);
        }
        // A handler counts columns in bytes, the client in UTF-16 units.
        WireColumns columns(*documentManager_);
        const std::string uri = WireColumns::documentOf(params);
        json request = params;
        columns.receive(request, uri);
        json result = handler->second(request);
        columns.send(result, uri);
        return result;
    }

    void MTypeLanguageServer::dispatchNotification(const std::string& method, const json& params)
    {
        if (method == "exit")
        {
            shouldExit_ = true;
            return;
        }
        // Only `exit` counts outside a session. Unknown notifications
        // (`initialized`, `$/setTrace`, ...) are ignored; `$/cancelRequest`
        // never gets here (MessageQueue).
        const auto handler = notificationHandlers_.find(method);
        if (state_ != State::Running || handler == notificationHandlers_.end()) return;
        try
        {
            handler->second(params);
        }
        catch (...)
        {
            logCurrentFailure(method);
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
        json params = {
            {"uri", uri},
            {"diagnostics", toJsonArray(diagnostics)}
        };
        WireColumns(*documentManager_).send(params, uri);
        send(JsonRpc::createNotification("textDocument/publishDiagnostics", params));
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

    void MTypeLanguageServer::logCurrentFailure(const std::string& what)
    {
        const Failure failure = currentFailure();
        logMessage(failure.code == ErrorCode::InternalError ? LogLevel::Error : LogLevel::Warning,
            what + " failed: " + failure.message);
    }

    void MTypeLanguageServer::send(const std::string& message)
    {
        JsonRpc::writeMessage(out_, message);
    }
} // namespace mtype::lsp
