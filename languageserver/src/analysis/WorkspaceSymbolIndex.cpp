#include "WorkspaceSymbolIndex.hpp"

#include "WorkspaceFileParser.hpp"
#include "ImportProximity.hpp"
#include "../utils/MtFileWalker.hpp"
#include "../utils/PathText.hpp"
#include "../utils/StringUtils.hpp"
#include "../utils/UriUtils.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <utility>

namespace fs = std::filesystem;

namespace mtype::lsp::analysis
{
    namespace
    {
        // toLowerAscii lives in utils/StringUtils.hpp — shared with the
        // completion handler so both call sites have one definition.
        using mtype::lsp::utils::toLowerAscii;

        bool startsWithCaseInsensitive(const std::string& text,
                                       const std::string& prefix)
        {
            if (prefix.size() > text.size()) return false;
            for (std::size_t i = 0; i < prefix.size(); ++i)
            {
                const auto a = static_cast<unsigned char>(text[i]);
                const auto b = static_cast<unsigned char>(prefix[i]);
                if (std::tolower(a) != std::tolower(b)) return false;
            }
            return true;
        }

        // Orders `results` best-first and keeps at most `maxResults`: an
        // exact (case-insensitive) match of `loweredQuery` first, then by
        // lowercased name, original spelling and file URI so the output is
        // deterministic. Shared by findByPrefix and listAll so both rank the
        // same way. Runs on the caller's copy, outside the index mutex.
        std::vector<WorkspaceSymbol> rankAndTake(std::vector<WorkspaceSymbol> results,
                                                 const std::string& loweredQuery,
                                                 std::size_t maxResults,
                                                 const std::string& referencingPath = {})
        {
            // Pre-compute lowered names once so the comparator reduces to
            // cached-string comparisons instead of re-lowering both sides
            // on every call. MYT-441: with a referencing file, same-named
            // symbols rank nearest first (before the file-URI tiebreak).
            struct Ranked {
                std::size_t idx;
                std::string lowered;
                ImportProximity proximity;
            };
            std::vector<Ranked> ranked;
            ranked.reserve(results.size());
            for (std::size_t i = 0; i < results.size(); ++i)
            {
                ranked.push_back({ i, toLowerAscii(results[i].name),
                                   importProximity(results[i].fileUri, referencingPath) });
            }

            const auto better = [&loweredQuery, &results](const Ranked& a, const Ranked& b)
            {
                const bool aExact = a.lowered == loweredQuery;
                const bool bExact = b.lowered == loweredQuery;
                if (aExact != bExact) return aExact;
                if (a.lowered != b.lowered) return a.lowered < b.lowered;
                const auto& sa = results[a.idx];
                const auto& sb = results[b.idx];
                if (sa.name != sb.name) return sa.name < sb.name;
                if (a.proximity != b.proximity) return a.proximity < b.proximity;
                return sa.fileUri < sb.fileUri;
            };

            const std::size_t keep = std::min(ranked.size(), maxResults);
            std::partial_sort(ranked.begin(),
                              ranked.begin() + static_cast<std::ptrdiff_t>(keep),
                              ranked.end(), better);

            std::vector<WorkspaceSymbol> sorted;
            sorted.reserve(keep);
            for (std::size_t i = 0; i < keep; ++i)
            {
                sorted.push_back(std::move(results[ranked[i].idx]));
            }
            return sorted;
        }

        // Reads a file from disk into a string. Returns false on failure
        // (caller decides whether to silently skip or report).
        bool readFileFromDisk(const std::string& filePath, std::string& outContent)
        {
            std::ifstream stream(PathText::toPath(filePath));
            if (!stream.is_open()) return false;
            outContent.assign(
                (std::istreambuf_iterator<char>(stream)),
                std::istreambuf_iterator<char>());
            return true;
        }
    } // namespace

    void WorkspaceSymbolIndex::setReadyFuture(std::shared_future<void> future)
    {
        readyFuture_ = std::move(future);
    }

    bool WorkspaceSymbolIndex::waitForReady(std::chrono::milliseconds timeout) const
    {
        if (!readyFuture_.valid())
        {
            // No async build was ever scheduled — treat as ready (the
            // index might be empty, but we won't make consumers block
            // forever waiting for a future that doesn't exist).
            return true;
        }
        return readyFuture_.wait_for(timeout) == std::future_status::ready;
    }

    void WorkspaceSymbolIndex::buildFromWorkspace(const std::string& workspaceRoot)
    {
        const auto files = utils::MtFileWalker::findMtFiles(workspaceRoot);

        {
            // A (re)scan starts from scratch, except for files open in the
            // editor: their buffers take precedence over disk (MYT-432).
            std::lock_guard<std::mutex> lock(mutex_);
            if (!root_.empty() && root_ != workspaceRoot) workspaceFiles_.clear();
            root_ = workspaceRoot;
            for (const auto& path : files) workspaceFiles_.insert(UriUtils::filePathToUri(path));
            filesListed_ = true;
            std::vector<std::string> stale;
            for (const auto& key : indexedFiles_)
            {
                if (!bufferOwned_.count(key)) stale.push_back(key);
            }
            for (const auto& key : stale) dropFileLocked(key);
        }

        // One file per lock, so a didOpen or a read arriving mid-scan waits
        // for one file, not the whole workspace.
        for (const auto& path : files)
        {
            if (buildCancelled_) return;
            std::string content;
            if (!readFileFromDisk(path, content)) continue;

            const std::string key = UriUtils::filePathToUri(path);
            const auto version = diskVersion(key);
            if (version) indexContent(key, content, *version);
        }
    }

    void WorkspaceSymbolIndex::openFile(const std::string& fileUri, const std::string& content)
    {
        const std::string key = UriUtils::canonicalFileUri(fileUri);
        std::uint64_t version = 0;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            bufferOwned_.insert(key);
            version = ++lastVersion_;
        }
        indexContent(key, content, version);
    }

    void WorkspaceSymbolIndex::reindexFile(const std::string& fileUri)
    {
        // Disk path: a file-system event for a document the editor doesn't
        // own. The read happens outside the lock.
        const std::string key = UriUtils::canonicalFileUri(fileUri);
        std::string root;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            root = root_;
        }

        // The client also reports files in the folders that the scan skips.
        const std::string path = UriUtils::uriToFilePath(key);
        std::string content;
        if (!utils::MtFileWalker::isWorkspaceFile(root, path) || !readFileFromDisk(path, content)) return;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            workspaceFiles_.insert(key);
        }

        const auto version = diskVersion(key);
        if (version) indexContent(key, content, *version);
    }

    void WorkspaceSymbolIndex::reindexFile(const std::string& fileUri,
                                           const std::string& content)
    {
        // Buffer path. Preferred when the LSP has the live editor content
        // — without this, the auto-import quick fix would not see symbols
        // declared in unsaved files until they were saved.
        const std::string key = UriUtils::canonicalFileUri(fileUri);
        std::uint64_t version = 0;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            version = ++lastVersion_;
        }
        indexContent(key, content, version);
    }

    void WorkspaceSymbolIndex::invalidateFile(const std::string& fileUri)
    {
        const std::string key = UriUtils::canonicalFileUri(fileUri);
        std::lock_guard<std::mutex> lock(mutex_);
        workspaceFiles_.erase(key);
        // An open buffer outlives its file on disk; closing it drops it.
        if (bufferOwned_.count(key)) return;
        dropFileLocked(key);
    }

    void WorkspaceSymbolIndex::revertToDisk(const std::string& fileUri)
    {
        const std::string key = UriUtils::canonicalFileUri(fileUri);
        std::string root;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            root = root_;
        }

        // Disk I/O happens outside the lock. A file the initial scan would
        // not have picked up (outside the workspace, in a skipped folder, or
        // deleted) is dropped instead, so it doesn't linger in Ctrl+T.
        const std::string path = UriUtils::uriToFilePath(key);
        std::string content;
        const bool keep = utils::MtFileWalker::isWorkspaceFile(root, path)
                       && readFileFromDisk(path, content);

        std::uint64_t version = 0;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            bufferOwned_.erase(key);
            version = ++lastVersion_;
            if (keep) workspaceFiles_.insert(key);
            else {
                workspaceFiles_.erase(key);
                dropFileLocked(key);
            }
        }
        if (keep) indexContent(key, content, version); // a disk parse error keeps the last good entries
    }

    std::vector<std::string> WorkspaceSymbolIndex::workspaceFiles(const CancellationToken& cancellation) const
    {
        // Ready without a list: no scan was scheduled, or it was cancelled.
        while (!filesListed_ && !waitForReady(std::chrono::milliseconds(10))) cancellation.throwIfCancelled();

        std::vector<std::string> files;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            files.assign(workspaceFiles_.begin(), workspaceFiles_.end());
        }
        std::sort(files.begin(), files.end());
        return files;
    }

    std::optional<std::uint64_t> WorkspaceSymbolIndex::diskVersion(const std::string& key)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (bufferOwned_.count(key)) return std::nullopt; // the open buffer wins over disk
        return ++lastVersion_;
    }

    void WorkspaceSymbolIndex::indexContent(const std::string& key, const std::string& content,
                                            std::uint64_t version)
    {
        // Outside the lock: a request does not wait for a large file.
        auto parsed = WorkspaceFileParser::parse(key, content);
        if (!parsed) return; // parse error: keep the file's last good entries

        std::lock_guard<std::mutex> lock(mutex_);
        std::uint64_t& indexed = versionOf_[key];
        if (indexed > version) return; // newer content was indexed meanwhile, or the file dropped
        indexed = version;
        dropSymbolsLocked(key);
        addSymbolsLocked(key, std::move(parsed->symbols));
        typeGraph_.replaceFile(key, std::move(parsed->types));
        indexedFiles_.insert(key);
    }

    void WorkspaceSymbolIndex::dropFileLocked(const std::string& key)
    {
        dropSymbolsLocked(key);
        typeGraph_.removeFile(key);
        indexedFiles_.erase(key);
        versionOf_[key] = ++lastVersion_;
    }

    void WorkspaceSymbolIndex::addSymbolsLocked(const std::string& key,
                                                std::vector<WorkspaceSymbol> symbols)
    {
        if (symbols.empty()) return;

        std::vector<std::string> names;
        names.reserve(symbols.size());
        for (auto& sym : symbols)
        {
            names.push_back(sym.name);
            byName_[sym.name].push_back(std::move(sym));
        }
        byFile_[key] = std::move(names);
    }

    void WorkspaceSymbolIndex::dropSymbolsLocked(const std::string& key)
    {
        auto byFileIt = byFile_.find(key);
        if (byFileIt == byFile_.end()) return;

        for (const auto& name : byFileIt->second)
        {
            auto byNameIt = byName_.find(name);
            if (byNameIt == byName_.end()) continue;
            auto& vec = byNameIt->second;
            vec.erase(
                std::remove_if(vec.begin(), vec.end(),
                    [&key](const WorkspaceSymbol& s) {
                        return s.fileUri == key;
                    }),
                vec.end());
            if (vec.empty()) byName_.erase(byNameIt);
        }
        byFile_.erase(byFileIt);
    }

    std::vector<WorkspaceSymbol> WorkspaceSymbolIndex::findByName(
        const std::string& name, std::size_t maxResults, const std::string& referencingUri) const
    {
        std::vector<WorkspaceSymbol> results;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto it = byName_.find(name);
            if (it == byName_.end()) return {};
            results = it->second;
        }

        // Ranked BEFORE truncating, so the nearest declaration is never the
        // one cut (MYT-441); by file URI alone without a referencing file.
        const std::string referencingPath =
            referencingUri.empty() ? std::string{} : UriUtils::uriToFilePath(referencingUri);
        std::vector<std::pair<ImportProximity, std::size_t>> order;
        order.reserve(results.size());
        for (std::size_t i = 0; i < results.size(); ++i)
        {
            order.emplace_back(importProximity(results[i].fileUri, referencingPath), i);
        }
        std::sort(order.begin(), order.end(), [&results](const auto& a, const auto& b) {
            if (a.first != b.first) return a.first < b.first;
            return results[a.second].fileUri < results[b.second].fileUri;
        });

        std::vector<WorkspaceSymbol> sorted;
        sorted.reserve(std::min(order.size(), maxResults));
        for (std::size_t i = 0; i < order.size() && i < maxResults; ++i)
        {
            sorted.push_back(std::move(results[order[i].second]));
        }
        return sorted;
    }

    std::vector<WorkspaceSymbol> WorkspaceSymbolIndex::findByPrefix(
        const std::string& prefix, std::size_t maxResults, const std::string& referencingUri) const
    {
        if (prefix.empty() || maxResults == 0) return {};

        // Hold the mutex only long enough to copy the matching entries
        // into a local vector. The sort below operates on the copy,
        // so other readers and writers can proceed in parallel while
        // we rank.
        std::vector<WorkspaceSymbol> results;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            for (const auto& [name, symbols] : byName_)
            {
                if (!startsWithCaseInsensitive(name, prefix)) continue;
                results.insert(results.end(), symbols.begin(), symbols.end());
            }
        }

        if (results.empty()) return results;
        return rankAndTake(std::move(results), toLowerAscii(prefix), maxResults,
                           referencingUri.empty() ? std::string{} : UriUtils::uriToFilePath(referencingUri));
    }

    std::vector<WorkspaceSymbol> WorkspaceSymbolIndex::listAll(std::size_t maxResults) const
    {
        if (maxResults == 0) return {};

        std::vector<WorkspaceSymbol> results;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            for (const auto& [name, symbols] : byName_)
            {
                results.insert(results.end(), symbols.begin(), symbols.end());
            }
        }
        // No query, so no exact-match tier: the empty string never equals
        // a real symbol name and ranking falls through to alphabetical.
        return rankAndTake(std::move(results), std::string{}, maxResults);
    }

    std::string WorkspaceSymbolIndex::computeImportSpelling(
        const std::string& symbolFilePath,
        const std::string& referencingFilePath)
    {
        try
        {
            const fs::path target = PathText::toPath(symbolFilePath);
            const fs::path source = PathText::toPath(referencingFilePath);
            fs::path sourceDir = source.parent_path();

            // Compute relative path from the source file's directory.
            std::error_code ec;
            fs::path rel = fs::relative(target, sourceDir, ec);
            if (ec || rel.empty())
            {
                return symbolFilePath;
            }

            // mType requires the explicit `.mt` suffix in import paths
            // (the parser rejects extensionless imports — see test
            // suites under tests/testFiles/import/error/). If somehow
            // the symbol path didn't carry it, append.
            std::string spelling = PathText::toGenericUtf8(rel);
            if (spelling.size() < 3
                || spelling.compare(spelling.size() - 3, 3, ".mt") != 0)
            {
                spelling += ".mt";
            }

            // Ensure relative imports start with `./` so the parser
            // recognises them as relative.
            if (!spelling.empty() && spelling[0] != '.' && spelling[0] != '/')
            {
                spelling = "./" + spelling;
            }
            return spelling;
        }
        catch (const std::exception& e)
        {
            std::cerr << "[mType LSP] computeImportSpelling failed for "
                      << symbolFilePath << " from " << referencingFilePath
                      << ": " << e.what() << std::endl;
            return symbolFilePath;
        }
        catch (...)
        {
            std::cerr << "[mType LSP] computeImportSpelling failed for "
                      << symbolFilePath << " from " << referencingFilePath
                      << ": unknown exception" << std::endl;
            return symbolFilePath;
        }
    }
}
