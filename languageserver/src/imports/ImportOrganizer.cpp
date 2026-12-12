#include "ImportOrganizer.hpp"

#include <algorithm>
#include <tuple>

namespace mtype::lsp::imports
{
    namespace
    {
        bool isBlankText(const std::string& text)
        {
            return text.find_first_not_of(" \t\r\n\f\v") == std::string::npos;
        }

        std::size_t lineStartOf(const std::string& content, std::size_t offset)
        {
            if (offset == 0) return 0;
            const std::size_t nl = content.rfind('\n', offset - 1);
            return nl == std::string::npos ? 0 : nl + 1;
        }

        // Just past the '\n' ending the line `offset` is on (or the end).
        std::size_t nextLineStart(const std::string& content, std::size_t offset)
        {
            const std::size_t nl = content.find('\n', offset);
            return nl == std::string::npos ? content.size() : nl + 1;
        }

        // The non-blank lines of `text`, without line breaks or trailing blanks.
        std::vector<std::string> commentLines(const std::string& text)
        {
            std::vector<std::string> out;
            std::size_t start = 0;
            while (start < text.size()) {
                std::size_t end = text.find('\n', start);
                if (end == std::string::npos) end = text.size();
                std::string line = text.substr(start, end - start);
                while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) line.pop_back();
                if (!isBlankText(line)) out.push_back(std::move(line));
                start = end + 1;
            }
            return out;
        }

        struct Block
        {
            std::vector<const ImportStatement*> statements;
            std::size_t start = 0;  // the first statement's line
            std::size_t end = 0;    // the first non-blank line after the last one
        };

        struct Group
        {
            std::vector<std::string> comment;
            std::vector<const ImportStatement*> statements;
        };

        // One output statement: a canonical one, or a verbatim (pinned) one.
        struct Entry
        {
            std::string path;
            bool wildcard = false;
            std::vector<ImportName> names;
            std::string verbatim;
        };

        // The statements that open the file's code, each alone on its line(s).
        std::optional<Block> leadingBlock(const std::string& content, const std::vector<ImportStatement>& statements)
        {
            if (statements.empty() || statements.front().firstToken != 0) return std::nullopt;
            Block block;
            for (const auto& st : statements) {
                if (!block.statements.empty() && st.firstToken != block.statements.back()->lastToken + 1) break;
                const std::size_t lineStart = lineStartOf(content, st.start);
                if (!isBlankText(content.substr(lineStart, st.start - lineStart)) || st.codeAfter) break;
                block.statements.push_back(&st);
            }
            if (block.statements.empty()) return std::nullopt;
            block.start = lineStartOf(content, block.statements.front()->start);
            block.end = nextLineStart(content, block.statements.back()->end);
            while (block.end < content.size()) {
                const std::size_t next = nextLineStart(content, block.end);
                if (!isBlankText(content.substr(block.end, next - block.end))) break;
                block.end = next;
            }
            return block;
        }

        std::vector<Group> groupsOf(const std::string& content, const Block& block)
        {
            std::vector<Group> groups(1);
            for (std::size_t k = 0; k < block.statements.size(); ++k) {
                if (k > 0) {
                    const std::size_t gapStart = nextLineStart(content, block.statements[k - 1]->end);
                    const std::size_t gapEnd = lineStartOf(content, block.statements[k]->start);
                    auto comment = commentLines(gapEnd > gapStart ? content.substr(gapStart, gapEnd - gapStart) : "");
                    if (!comment.empty()) groups.push_back(Group{std::move(comment), {}});
                }
                groups.back().statements.push_back(block.statements[k]);
            }
            return groups;
        }

        std::string canonical(const Entry& e)
        {
            if (e.wildcard) return "import * from \"" + e.path + "\";";
            std::string list;
            for (const auto& n : e.names) {
                if (!list.empty()) list += ", ";
                list += n.alias.empty() ? n.name : n.name + " as " + n.alias;
            }
            return "import { " + list + " } from \"" + e.path + "\";";
        }

        int relativeDepth(const std::string& path)
        {
            int depth = 0;
            for (std::size_t pos = path.find("../"); pos != std::string::npos; pos = path.find("../", pos + 3)) ++depth;
            return depth;
        }

        // The merged list minus what the caller drops, unless that empties it.
        void pruneNames(Entry& entry, const OrganizeOptions& options)
        {
            if (!options.dropName || entry.wildcard || !entry.verbatim.empty()) return;
            std::vector<ImportName> kept;
            for (const auto& n : entry.names) {
                if (!options.dropName(n)) kept.push_back(n);
            }
            if (!kept.empty()) entry.names = std::move(kept);
        }

        // The parser keeps one alias per name in a statement, so `{ Vec as A }`
        // and `{ Vec as B }` must not merge; nor `{ Vec }` and `{ Vec as A }`,
        // which would list one name twice.
        bool aliasesClash(const Entry& entry, const std::vector<ImportName>& names)
        {
            for (const auto& mine : entry.names) {
                for (const auto& theirs : names) {
                    if (mine.name == theirs.name && mine.alias != theirs.alias) return true;
                }
            }
            return false;
        }

        void addEntry(std::vector<Entry>& entries, const std::string& content, const ImportStatement& st)
        {
            if (st.commentInside || !st.trailingComment.empty()) {
                std::string text = content.substr(st.start, st.end - st.start);
                if (!st.trailingComment.empty()) text += " " + st.trailingComment;
                entries.push_back(Entry{st.path, st.kind == ImportKind::Wildcard, {}, std::move(text)});
                return;
            }
            const bool wildcard = st.kind == ImportKind::Wildcard;
            auto same = std::find_if(entries.begin(), entries.end(), [&](const Entry& e) {
                return e.verbatim.empty() && e.wildcard == wildcard && e.path == st.path
                    && !aliasesClash(e, st.names);
            });
            if (same == entries.end()) {
                entries.push_back(Entry{st.path, wildcard, {}, {}});
                same = entries.end() - 1;
            }
            if (!wildcard) same->names.insert(same->names.end(), st.names.begin(), st.names.end());
        }

        std::vector<std::string> organizeGroup(const std::string& content, const Group& group,
                                               const OrganizeOptions& options)
        {
            std::vector<std::string> lines;
            std::vector<Entry> entries;
            for (const auto* st : group.statements) {
                if (st->isLibrary()) {
                    lines.push_back(content.substr(st->start, st->end - st->start)
                                    + (st->trailingComment.empty() ? "" : " " + st->trailingComment));
                    continue;
                }
                if (options.removeStatement && options.removeStatement(*st)) continue;
                addEntry(entries, content, *st);
            }
            auto byName = [](const ImportName& a, const ImportName& b) { return std::tie(a.name, a.alias) < std::tie(b.name, b.alias); };
            auto sameName = [](const ImportName& a, const ImportName& b) { return a.name == b.name && a.alias == b.alias; };
            for (auto& e : entries) {
                pruneNames(e, options);
                std::sort(e.names.begin(), e.names.end(), byName);
                e.names.erase(std::unique(e.names.begin(), e.names.end(), sameName), e.names.end());
            }
            auto text = [](const Entry& e) { return e.verbatim.empty() ? canonical(e) : e.verbatim; };
            std::stable_sort(entries.begin(), entries.end(), [&](const Entry& a, const Entry& b) {
                return std::make_tuple(relativeDepth(a.path), a.path, text(a))
                     < std::make_tuple(relativeDepth(b.path), b.path, text(b));
            });
            for (const auto& e : entries) lines.push_back(text(e));
            return lines;
        }
    }

    std::optional<OrganizeEdit> organizeLeadingImports(const std::string& content,
                                                       const std::vector<token::Token>& tokens,
                                                       const OrganizeOptions& options)
    {
        const auto statements = scanImports(tokens, content);
        const auto block = leadingBlock(content, statements);
        if (!block) return std::nullopt;

        const std::string nl = content.find("\r\n") != std::string::npos ? "\r\n" : "\n";
        std::string text;
        for (const auto& group : groupsOf(content, *block)) {
            const auto lines = organizeGroup(content, group, options);
            if (lines.empty()) continue;  // every statement removed: its comment goes too
            for (const auto& line : group.comment) text += line + nl;
            for (const auto& line : lines) text += line + nl;
        }
        const bool codeFollows = block->end < content.size();
        if (codeFollows && !text.empty()) text += nl;  // exactly one blank line before the code
        if (!codeFollows && !content.empty() && content.back() != '\n' && text.size() >= nl.size()) {
            text.resize(text.size() - nl.size());  // the file had no final newline
        }
        if (content.compare(block->start, block->end - block->start, text) == 0) return std::nullopt;
        return OrganizeEdit{block->start, block->end, std::move(text)};
    }

    std::string applyOrganizeEdit(const std::string& content, const OrganizeEdit& edit)
    {
        std::string out = content;
        out.replace(edit.start, edit.end - edit.start, edit.replacement);
        return out;
    }
}
