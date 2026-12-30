#include "ImportGraph.hpp"

#include "WorkspaceSymbolIndex.hpp"
#include "../DocumentManager.hpp"
#include "../imports/ImportStatements.hpp"
#include "../utils/FileText.hpp"
#include "../utils/UriUtils.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

namespace mtype::lsp::analysis
{
    namespace
    {
        // "road" for ".../Road.mt": two spellings of one file have it in common.
        std::string nameOf(const std::string& path)
        {
            std::string name = path.substr(path.find_last_of("/\\") + 1);  // npos + 1 is 0
            std::transform(name.begin(), name.end(), name.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            const std::string extension = ".mt";
            const bool hasExtension = name.size() > extension.size()
                && name.compare(name.size() - extension.size(), extension.size(), extension) == 0;
            return hasExtension ? name.substr(0, name.size() - extension.size()) : name;
        }

        std::string folderOf(const std::string& path)
        {
            const std::size_t slash = path.find_last_of("/\\");
            return slash == std::string::npos ? "" : path.substr(0, slash);
        }
    }

    ImportGraph::ImportGraph(const DocumentManager& documents, const ReferenceCandidates& candidates,
                             const WorkspaceSymbolIndex* index, const CancellationToken& cancellation)
        : documents_(documents), candidates_(candidates), index_(index), cancellation_(cancellation)
    {
    }

    void ImportGraph::readImports()
    {
        isRead_ = true;
        const auto add = [this](const std::string& file, const std::string& text) {
            for (auto& path : imports::importedPathsIn(text)) {
                auto& imports = importsByName_[nameOf(path)];
                imports.push_back({file, std::move(path)});
            }
        };
        std::unordered_set<std::string> open;
        for (const auto& uri : documents_.getAllOpenUris()) {
            open.insert(UriUtils::canonicalFileUri(uri));
            add(uri, documents_.getDocument(uri)->content);
        }
        if (!index_) return;
        for (const auto& uri : index_->workspaceFiles(cancellation_)) {
            cancellation_.throwIfCancelled();
            std::string text;
            if (!open.count(uri) && utils::readFileText(UriUtils::uriToFilePath(uri), text)) add(uri, text);
        }
    }

    std::string ImportGraph::resolved(const std::string& file, const std::string& path)
    {
        const std::string from = UriUtils::uriToFilePath(file);
        const auto [it, isNew] = resolved_.try_emplace(folderOf(from) + "\n" + path);
        if (isNew) it->second = documents_.importedFile(from, path);
        return it->second;
    }

    const std::vector<std::string>& ImportGraph::directImports(const std::string& file)
    {
        const auto [it, isNew] = directImports_.try_emplace(file);
        if (!isNew) return it->second;
        cancellation_.throwIfCancelled();
        if (const auto joined = joined_.find(file); joined != joined_.end()) it->second = joined->second;
        std::string text;
        if (const auto* doc = candidates_.documentOf(file)) text = doc->content;
        else if (!utils::readFileText(file, text)) return it->second;
        for (const auto& path : imports::importedPathsIn(text)) {
            if (std::string imported = resolved(file, path); !imported.empty()) it->second.push_back(std::move(imported));
        }
        return it->second;
    }

    const std::vector<std::string>& ImportGraph::directImporters(const std::string& file)
    {
        const auto [it, isNew] = directImporters_.try_emplace(file);
        if (!isNew) return it->second;
        cancellation_.throwIfCancelled();
        if (!isRead_) readImports();
        for (const auto& [importing, imported] : joined_) {
            if (std::find(imported.begin(), imported.end(), file) != imported.end()) it->second.push_back(importing);
        }
        if (const auto imports = importsByName_.find(nameOf(file)); imports != importsByName_.end()) {
            for (const auto& import : imports->second) {
                if (resolved(import.file, import.path) == file) it->second.push_back(canonicalPath(import.file));
            }
        }
        return it->second;
    }

    ImportGraph::Files ImportGraph::reachedFrom(std::vector<std::string> files, const Next& next) const
    {
        Files reached(files.begin(), files.end());
        while (!files.empty()) {
            const std::string file = std::move(files.back());
            files.pop_back();
            for (const auto& other : next(file)) {
                if (reached.insert(other).second) files.push_back(other);
            }
        }
        return reached;
    }

    const ImportGraph::Files& ImportGraph::importsOf(const std::string& file)
    {
        const auto [it, isNew] = importsOf_.try_emplace(file);
        if (isNew) it->second = reachedFrom({file}, [this](const std::string& from) -> auto& { return directImports(from); });
        return it->second;
    }

    const ImportGraph::Files& ImportGraph::programsWith(const std::string& file)
    {
        const auto [it, isNew] = programsWith_.try_emplace(file);
        if (!isNew) return it->second;
        const Files importers = reachedFrom({file}, [this](const std::string& to) -> auto& { return directImporters(to); });
        it->second = reachedFrom({importers.begin(), importers.end()},
                                 [this](const std::string& from) -> auto& { return directImports(from); });
        return it->second;
    }

    std::vector<std::string> ImportGraph::rootsOf(const std::string& file)
    {
        const Files importers = reachedFrom({file}, [this](const std::string& to) -> auto& { return directImporters(to); });
        std::vector<std::string> sorted(importers.begin(), importers.end());
        std::sort(sorted.begin(), sorted.end());
        std::vector<std::string> roots;
        for (const auto& candidate : sorted) {
            // Files that import each other are one start, that of the first.
            const Files& reached = importsOf(candidate);
            const auto& above = directImporters(candidate);
            const bool isImported = std::any_of(above.begin(), above.end(),
                                                [&reached](const std::string& importer) { return !reached.count(importer); });
            const bool isKnown = std::any_of(roots.begin(), roots.end(),
                                             [&](const std::string& root) { return importsOf(root).count(candidate) > 0; });
            if (!isImported && !isKnown) roots.push_back(candidate);
        }
        return roots;
    }

    void ImportGraph::join(const std::string& file, const std::string& other)
    {
        joined_[file].push_back(other);
        directImports_.clear();
        directImporters_.clear();
        importsOf_.clear();
        programsWith_.clear();
    }

    std::vector<std::string> ImportGraph::joinedTo(const std::string& file)
    {
        std::vector<std::string> all;
        for (const auto& [importing, imported] : joined_) {
            if (importsOf(file).count(importing)) all.insert(all.end(), imported.begin(), imported.end());
        }
        return all;
    }
}
