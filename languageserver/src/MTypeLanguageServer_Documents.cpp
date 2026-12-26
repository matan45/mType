#include "MTypeLanguageServer.hpp"
#include "protocol/RequestParams.hpp"
#include "utils/UriUtils.hpp"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <iostream>
#include <utility>

// Document sync, watched files, and keeping the workspace index in step with
// them. Split from MTypeLanguageServer.cpp, which keeps the routing.

namespace mtype::lsp
{
    namespace
    {
        // Idle window for what each keystroke would start again: the reindex
        // of the file and the refresh of its importers. Tuned to absorb a fast
        // typing burst (~5 keys/sec) without blocking the moment the user
        // pauses. Tweak if it feels sluggish.
        constexpr auto kDebounceWindow = std::chrono::milliseconds(250);

        // Nothing above the task's thread catches: an exception here would end
        // the server.
        void runReindex(const std::string& uri,
                        const std::function<void(analysis::WorkspaceSymbolIndex&)>& work,
                        analysis::WorkspaceSymbolIndex& index)
        {
            try
            {
                work(index);
            }
            catch (const std::exception& e)
            {
                std::cerr << "[mtype-lsp] reindexing " << uri << " failed: " << e.what() << "\n";
            }
            catch (...)
            {
                std::cerr << "[mtype-lsp] reindexing " << uri << " failed\n";
            }
        }

        std::string normalizedLowerPathFromUri(const std::string& uri)
        {
            std::string path = UriUtils::uriToFilePath(uri);
            std::replace(path.begin(), path.end(), '\\', '/');
            std::transform(path.begin(), path.end(), path.begin(),
                [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
            return path;
        }

        bool endsWith(const std::string& value, const std::string& suffix)
        {
            return value.size() >= suffix.size()
                && value.compare(value.size() - suffix.size(), suffix.size(), suffix) == 0;
        }

        bool isMtFileUri(const std::string& uri)
        {
            return endsWith(normalizedLowerPathFromUri(uri), ".mt");
        }

        // A .mtproj, or the manifest of a package in an mt_modules/.
        bool isProjectConfigUri(const std::string& uri)
        {
            const std::string path = normalizedLowerPathFromUri(uri);
            return endsWith(path, ".mtproj")
                || (path.find("/mt_modules/") != std::string::npos && endsWith(path, "/mtpkg.json"));
        }
    }

    void MTypeLanguageServer::handleDidOpenTextDocument(const json& params)
    {
        const std::string uri = RequestParams::documentUri(params);
        const auto [text, version] = RequestParams::decode([&]() {
            const json& textDocument = params.at("textDocument");
            return std::pair(textDocument.at("text").get<std::string>(), textDocument.at("version").get<int>());
        });

        documentManager_->openDocument(uri, text, version);
        diagnosticsHandler_->publishDiagnostics(uri);
        scheduleImporterRefresh();

        // Keep the workspace symbol index in sync with the newly-parsed
        // document so the missing-import quick fix can surface symbols
        // defined in files that have just been opened. The buffer is
        // indexed directly so unsaved changes (LSP can reopen a dirty
        // document) are visible immediately, and the index treats the
        // file as owned by it: disk events leave it alone until close
        // (MYT-432). Cancelling first stops a revert queued by a didClose
        // moments ago from overwriting this buffer.
        cancelDebounced(uri);
        workspaceIndex_->openFile(uri, text);
    }

    void MTypeLanguageServer::handleDidChangeTextDocument(const json& params)
    {
        const std::string uri = RequestParams::documentUri(params);
        const int version = RequestParams::decode([&]() {
            return params.at("textDocument").at("version").get<int>();
        });
        const auto changes = RequestParams::member<std::vector<json>>(params, "contentChanges");
        if (changes.empty()) return;

        // Full sync: each change is the whole text, applied in order, so the
        // last one is the document.
        const auto text = RequestParams::member<std::string>(changes.back(), "text");
        if (documentManager_->updateDocument(uri, text, version) == UpdateResult::Stale)
        {
            // Not newer than what we hold (MYT-422): applying it would revert newer text, and
            // reindexing it would feed the workspace index old content. Drop it.
            const Document* doc = documentManager_->getDocument(uri);
            std::cerr << "[mtype-lsp] ignoring stale didChange for " << uri << " v" << version
                      << " (have v" << (doc != nullptr ? doc->version : -1) << ")\n";
            return;
        }
        diagnosticsHandler_->publishDiagnostics(uri);
        scheduleImporterRefresh();
        // Refresh the workspace index entries for this file.
        // Debounced so a typing burst only fires one reindex after the
        // user pauses (full lex+parse on every keystroke is wasteful).
        // The buffer is captured by value so the index sees the user's
        // unsaved changes, not whatever happens to be on disk.
        scheduleDebounced(uri, [uri, text](analysis::WorkspaceSymbolIndex& idx) {
            idx.reindexFile(uri, text);
        });
    }

    void MTypeLanguageServer::handleDidCloseTextDocument(const json& params)
    {
        const std::string uri = RequestParams::documentUri(params);
        const bool importersSawUnsavedText = documentManager_->closeDocument(uri);
        // MYT-447 — the file still exists on disk, so closing its tab must
        // not remove its symbols (that hid them from Ctrl+T and Add import).
        // Rebuild them from disk instead. Going through the debouncer also
        // cancels any still-queued reindex of the unsaved buffer.
        scheduleDebounced(uri, [uri](analysis::WorkspaceSymbolIndex& idx) {
            idx.revertToDisk(uri);
        });
        // MYT-426 — documents importing the closed file read its unsaved
        // text; discarding it sends no watched-file event, so refresh here.
        if (importersSawUnsavedText)
        {
            refreshOpenDocuments();
        }
    }

    void MTypeLanguageServer::scheduleDebounced(
        const std::string& uri,
        std::function<void(analysis::WorkspaceSymbolIndex&)> work)
    {
        // Held until the task is counted, so stopBackgroundWork can't miss it.
        std::lock_guard<std::mutex> lock(reindexDebouncer_->mutex);
        const std::uint64_t version = ++reindexDebouncer_->versions[uri];

        auto task = [uri, work = std::move(work), version, debouncer = reindexDebouncer_, idx = workspaceIndex_]() mutable
        {
            // Check and work under one lock (MYT-426): otherwise a didOpen
            // landing between them can't cancel a queued revertToDisk, which
            // then runs after openFile and takes the reopened buffer's
            // ownership away. Lock order is debouncer -> index -> type graph;
            // the main thread never holds an index lock while it takes this
            // one, so this can't deadlock. It waits at most for one reindex.
            std::unique_lock<std::mutex> lock(debouncer->mutex);
            debouncer->changed.wait_for(lock, kDebounceWindow, [&] { return debouncer->stopping; });
            // Otherwise a newer request came in, or the server is ending.
            if (!debouncer->stopping && debouncer->versions[uri] == version)
            {
                runReindex(uri, work, *idx);
            }
            idx.reset();
            --debouncer->tasks;
            debouncer->changed.notify_all();
        };
        util::StackSizedThread(kIndexStackBytes, std::move(task)).detach();
        ++reindexDebouncer_->tasks;
    }

    void MTypeLanguageServer::stopBackgroundWork()
    {
        workspaceIndex_->cancelBuild();
        {
            std::unique_lock<std::mutex> lock(reindexDebouncer_->mutex);
            reindexDebouncer_->stopping = true;
            reindexDebouncer_->changed.notify_all();
            reindexDebouncer_->changed.wait(lock, [this] { return reindexDebouncer_->tasks == 0; });
        }
        workspaceScan_.join();
    }

    void MTypeLanguageServer::cancelDebounced(const std::string& uri)
    {
        std::lock_guard<std::mutex> lock(reindexDebouncer_->mutex);
        ++reindexDebouncer_->versions[uri];
    }

    void MTypeLanguageServer::handleDidChangeWatchedFiles(const json& params)
    {
        bool mtFilesChanged = false;
        bool projectConfigChanged = !params.contains("changes") || !params["changes"].is_array();

        if (params.contains("changes") && params["changes"].is_array())
        {
            for (const auto& change : params["changes"])
            {
                if (!change.contains("uri") || !change["uri"].is_string()) continue;
                const std::string uri = change["uri"];

                if (isProjectConfigUri(uri))
                {
                    projectConfigChanged = true;
                }

                if (!isMtFileUri(uri)) continue;

                mtFilesChanged = true;
                applyMtFileChange(uri, change.value("type", 2));
            }
        }

        if (!mtFilesChanged && !projectConfigChanged) return;

        // An alias may have moved, or a file has another nearest .mtproj:
        // every parsed import may now resolve elsewhere; without this,
        // unresolved-type diagnostics would keep flagging a type until the
        // server restarted (MYT-440).
        if (projectConfigChanged)
        {
            projectConfig_->reload();
            documentManager_->clearImportCache();
        }
        refreshOpenDocuments();
    }

    void MTypeLanguageServer::applyMtFileChange(const std::string& uri, int type)
    {
        // MYT-426 — a content change (2) drops only this file's parsed
        // import; a create (1) or delete (3) can change what other imports
        // resolve to, so it drops them all.
        documentManager_->importFileChanged(uri, type != 2);

        // Files open in the editor are skipped by the index itself:
        // their buffer takes precedence over disk (MYT-432).
        if (type == 3)
        {
            workspaceIndex_->invalidateFile(uri);
        }
        else
        {
            workspaceIndex_->reindexFile(uri);
        }
    }

    void MTypeLanguageServer::refreshOpenDocuments()
    {
        // doc->diagnostics is the cached parse output; without a reparse
        // the previous import-not-found error survives even after the
        // alias map or workspace file set changes. publishDiagnostics
        // then validates imports against the refreshed state.
        for (const auto& uri : documentManager_->getAllOpenUris()) refreshDocument(uri);
    }

    void MTypeLanguageServer::refreshDocument(const std::string& uri)
    {
        documentManager_->parseDocument(uri);
        diagnosticsHandler_->publishDiagnostics(uri);
    }

    void MTypeLanguageServer::scheduleImporterRefresh()
    {
        if (documentManager_->staleImporter()) importerRefreshDue_ = std::chrono::steady_clock::now() + kDebounceWindow;
    }

    void MTypeLanguageServer::refreshNextImporter()
    {
        const auto uri = state_ == State::Running ? documentManager_->staleImporter() : std::nullopt;
        if (!uri)
        {
            importerRefreshDue_.reset();
            return;
        }
        try
        {
            refreshDocument(*uri);
        }
        catch (...)
        {
            logCurrentFailure("refreshing " + *uri);
        }
    }
} // namespace mtype::lsp
