#include "ReferenceCandidates.hpp"

#include "WorkspaceSymbolIndex.hpp"
#include "../DocumentManager.hpp"
#include "../utils/ImportPathResolver.hpp"
#include "../utils/PathText.hpp"
#include "../utils/UriUtils.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>

namespace mtype::lsp::analysis
{
    namespace
    {
        bool readFile(const std::string& path, std::string& text)
        {
            std::ifstream stream(PathText::toPath(path), std::ios::binary | std::ios::ate);
            if (!stream) return false;
            const std::streamoff size = stream.tellg();
            if (size < 0) return false;
            text.resize(static_cast<std::size_t>(size));
            stream.seekg(0);
            stream.read(text.data(), size);
            text.resize(static_cast<std::size_t>(stream.gcount()));
            return true;
        }

        bool isWordCharacter(char c)
        {
            return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
        }
    }

    bool mentions(const std::string& text, const std::string& name)
    {
        if (name.empty()) return false;
        for (std::size_t at = text.find(name); at != std::string::npos; at = text.find(name, at + 1))
        {
            const std::size_t end = at + name.size();
            if ((at == 0 || !isWordCharacter(text[at - 1])) && (end == text.size() || !isWordCharacter(text[end])))
            {
                return true;
            }
        }
        return false;
    }

    std::string canonicalPath(const std::string& file)
    {
        return utils::normalizeImportPath(UriUtils::uriToFilePath(file));
    }

    ReferenceCandidates::ReferenceCandidates(DocumentManager& documents, const WorkspaceSymbolIndex* index,
                                             const CancellationToken& cancellation)
        : documents_(documents), index_(index), cancellation_(cancellation), uris_(documents.getAllOpenUris())
    {
        std::sort(uris_.begin(), uris_.end());
        openCount_ = uris_.size();
        // By path: editors spell a URI in their own way (`c%3A`).
        for (const auto& uri : uris_) uriOf_.emplace(canonicalPath(uri), uri);
    }

    ReferenceCandidates::~ReferenceCandidates()
    {
        for (std::size_t i = openCount_; i < uris_.size(); ++i) documents_.closeDocument(uris_[i]);
    }

    void ReferenceCandidates::addFilesWith(const std::string& name)
    {
        if (index_) addFilesWith(name, index_->workspaceFiles(cancellation_));
    }

    void ReferenceCandidates::addFilesWith(const std::string& name, const std::vector<std::string>& files)
    {
        for (const auto& file : files)
        {
            cancellation_.throwIfCancelled();
            std::string text;
            if (readFile(UriUtils::uriToFilePath(file), text) && mentions(text, name)) load(file, text);
        }
        std::sort(uris_.begin() + static_cast<std::ptrdiff_t>(openCount_), uris_.end());
    }

    const Document* ReferenceCandidates::addFile(const std::string& file)
    {
        if (const auto it = uriOf_.find(canonicalPath(file)); it != uriOf_.end()) {
            return documents_.getDocument(it->second);
        }
        std::string text;
        if (!readFile(UriUtils::uriToFilePath(file), text)) return nullptr;
        const Document* doc = load(file, text);
        std::sort(uris_.begin() + static_cast<std::ptrdiff_t>(openCount_), uris_.end());
        return doc;
    }

    const Document* ReferenceCandidates::load(const std::string& file, const std::string& text)
    {
        const std::string uri = UriUtils::canonicalFileUri(file);
        // Open in the editor, whose text counts, or loaded already.
        if (!uriOf_.emplace(canonicalPath(file), uri).second) return nullptr;
        documents_.openDiskSnapshot(uri, text);
        uris_.push_back(uri);
        return documents_.getDocument(uri);
    }
}
