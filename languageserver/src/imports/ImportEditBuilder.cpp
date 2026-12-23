#include "ImportEditBuilder.hpp"

#include "../DocumentManager.hpp"
#include "../analysis/WorkspaceSymbolIndex.hpp"
#include "../utils/ImportPathResolver.hpp"
#include "../utils/ImportUtils.hpp"
#include "../utils/PathText.hpp"
#include "../utils/ProjectConfigProvider.hpp"
#include "../utils/TokenOffsets.hpp"
#include "../utils/UriUtils.hpp"

#include "../../../mType/util/ImportScan.hpp"

#include <filesystem>
#include <unordered_set>

namespace fs = std::filesystem;

namespace mtype::lsp::imports
{
    namespace
    {
        // util::findImportInsertLine's window: imports live at the top.
        constexpr int kImportScanLines = 50;

        std::string joinNames(const std::vector<std::string>& names)
        {
            std::string out;
            for (const auto& name : names) out += (out.empty() ? "" : ", ") + name;
            return out;
        }

        bool endsWithMt(const std::string& spelling)
        {
            return spelling.size() >= 3 && spelling.compare(spelling.size() - 3, 3, ".mt") == 0;
        }

        std::vector<AliasDirectory> canonicalAliasDirectories(const ProjectConfigProvider& config)
        {
            std::vector<AliasDirectory> out;
            for (const auto& [alias, dirText] : config.getAliases()) {
                std::error_code ec;
                const fs::path dir = fs::weakly_canonical(PathText::toPath(dirText), ec);
                if (!ec) out.push_back(AliasDirectory{alias, PathText::toUtf8(dir)});
            }
            return out;
        }

        // The longest alias directory containing `symbolFilePath` (ties: alias name).
        std::string aliasSpelling(const std::vector<AliasDirectory>& dirs, const std::string& symbolFilePath)
        {
            std::error_code ec;
            const fs::path symbol = fs::weakly_canonical(PathText::toPath(symbolFilePath), ec);
            if (ec) return "";
            std::string best;
            std::string bestAlias;
            std::size_t bestLength = 0;
            for (const auto& [alias, directory] : dirs) {
                const std::string relText = PathText::toGenericUtf8(symbol.lexically_relative(PathText::toPath(directory)));
                if (relText.empty() || relText == "." || relText.rfind("..", 0) == 0) continue;
                if (directory.size() > bestLength || (directory.size() == bestLength && alias < bestAlias)) {
                    best = alias + "/" + relText;
                    bestAlias = alias;
                    bestLength = directory.size();
                }
            }
            if (!best.empty() && !endsWithMt(best)) best += ".mt";
            return best;
        }
    }

    std::string aliasImportSpelling(const ProjectConfigProvider& config, const std::string& symbolFilePath)
    {
        return aliasSpelling(canonicalAliasDirectories(config), symbolFilePath);
    }

    ImportEditBuilder::ImportEditBuilder(const Document& doc, std::shared_ptr<ProjectConfigProvider> config)
        : doc_(doc),
          config_(std::move(config)),
          docPath_(UriUtils::uriToFilePath(doc.uri)),
          statements_(scanImports(doc.tokens, doc.content)) {}

    const std::vector<std::string>& ImportEditBuilder::resolvedFiles() const
    {
        if (!resolvedFiles_) {
            std::vector<std::string> files;
            files.reserve(statements_.size());
            for (const auto& st : statements_) {
                files.push_back(st.isLibrary() ? std::string{}
                                               : utils::resolveImportFile(config_.get(), docPath_, st.path));
            }
            resolvedFiles_ = std::move(files);
        }
        return *resolvedFiles_;
    }

    const std::vector<AliasDirectory>& ImportEditBuilder::aliasDirectories() const
    {
        if (!aliasDirectories_) {
            aliasDirectories_ = config_ && config_->isLoaded() ? canonicalAliasDirectories(*config_)
                                                               : std::vector<AliasDirectory>{};
        }
        return *aliasDirectories_;
    }

    std::string ImportEditBuilder::spellingFor(const std::string& symbolPath) const
    {
        std::string alias = aliasSpelling(aliasDirectories(), symbolPath);
        if (!alias.empty()) return alias;
        return analysis::WorkspaceSymbolIndex::computeImportSpelling(symbolPath, docPath_);
    }

    // The line after the last import statement starting in the first lines,
    // past its `;` (a multi-line `import {` spans several); 0 without one.
    int ImportEditBuilder::newImportLine() const
    {
        const utils::TokenOffsets offsets(doc_.content);
        int line = -1;
        for (const auto& st : statements_) {
            if (offsets.positionOf(st.start).line < kImportScanLines) line = offsets.positionOf(st.end).line + 1;
        }
        return line >= 0 ? line : util::findImportInsertLine(doc_.content);
    }

    std::vector<TextEdit> ImportEditBuilder::edits(const std::vector<std::string>& names,
                                                   const std::string& symbolPath) const
    {
        const std::string target = utils::normalizeImportPath(symbolPath);
        const auto& files = resolvedFiles();
        std::unordered_set<std::string> listed;
        const ImportStatement* mergeInto = nullptr;
        for (std::size_t i = 0; i < statements_.size(); ++i) {
            const auto& st = statements_[i];
            if (files[i].empty() || files[i] != target) continue;
            if (st.kind == ImportKind::Wildcard) return {};  // the whole file is visible already
            for (const auto& n : st.names) listed.insert(n.name);
            if (!mergeInto) mergeInto = &st;
        }

        std::vector<std::string> missing;
        for (const auto& name : names) {
            if (listed.insert(name).second) missing.push_back(name);  // also drops repeats in `names`
        }
        if (missing.empty()) return {};

        if (mergeInto) {
            const Position at = utils::TokenOffsets(doc_.content).positionOf(mergeInto->lastNameEnd);
            TextEdit edit;
            edit.range.start = at;
            edit.range.end = at;
            edit.newText = ", " + joinNames(missing);
            return {edit};
        }
        return {utils::buildImportInsertEdit(newImportLine(), joinNames(missing), spellingFor(symbolPath))};
    }
}
