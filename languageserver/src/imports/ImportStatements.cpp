#include "ImportStatements.hpp"

#include "../utils/TokenOffsets.hpp"

#include "../../../mType/token/TokenType.hpp"

#include <cctype>
#include <optional>
#include <string_view>

namespace mtype::lsp::imports
{
    namespace
    {
        using token::Token;
        using token::TokenType;

        bool hasComment(const std::string& gap)
        {
            return gap.find("//") != std::string::npos || gap.find("/*") != std::string::npos;
        }

        class ImportParser
        {
        public:
            ImportParser(const std::vector<Token>& tokens, const std::string& content)
                : tokens_(tokens), content_(content), offsets_(content) {}

            // The statement whose `import` keyword is token `i`; nullopt when malformed.
            std::optional<ImportStatement> parseAt(std::size_t i) const;
            // Everything between `import` and `;`; `j` ends on the `;`.
            bool parseBody(std::size_t& j, ImportStatement& st) const;

        private:
            bool is(std::size_t i, TokenType type) const { return i < tokens_.size() && tokens_[i].type == type; }
            bool isWord(std::size_t i, const char* word) const
            {
                return is(i, TokenType::IDENTIFIER) && offsets_.text(tokens_[i]) == word;
            }
            bool parseNameList(std::size_t& j, ImportStatement& st) const;
            bool parseFromPath(std::size_t& j, ImportStatement& st) const;
            bool parsePath(std::size_t& j, ImportStatement& st) const;
            void finish(std::size_t semicolon, ImportStatement& st) const;

            const std::vector<Token>& tokens_;
            const std::string& content_;
            utils::TokenOffsets offsets_;
        };

        std::optional<ImportStatement> ImportParser::parseAt(std::size_t i) const
        {
            ImportStatement st;
            st.firstToken = i;
            st.start = offsets_.start(tokens_[i]);
            std::size_t j = i + 1;
            if (st.start == utils::TokenOffsets::npos || !parseBody(j, st) || !is(j, TokenType::SEMICOLON)) {
                return std::nullopt;
            }
            finish(j, st);
            return st;
        }

        bool ImportParser::parseBody(std::size_t& j, ImportStatement& st) const
        {
            if (is(j, TokenType::MULTIPLY)) {
                st.kind = ImportKind::Wildcard;
                ++j;
                return parseFromPath(j, st);
            }
            if (isWord(j, "lib")) {
                ++j;
                if (!is(j, TokenType::LBRACE)) {
                    st.kind = ImportKind::Library;
                    return parsePath(j, st);
                }
                st.kind = ImportKind::LibrarySelective;
                return parseNameList(j, st) && parseFromPath(j, st);
            }
            st.kind = ImportKind::Selective;
            return is(j, TokenType::LBRACE) && parseNameList(j, st) && parseFromPath(j, st);
        }

        // `{ A, B as C, }` with `j` on the `{`; leaves `j` past the `}`.
        bool ImportParser::parseNameList(std::size_t& j, ImportStatement& st) const
        {
            ++j;
            while (!is(j, TokenType::RBRACE)) {
                if (!is(j, TokenType::IDENTIFIER)) return false;
                ImportName name;
                name.name = offsets_.text(tokens_[j]);
                std::size_t lastEnd = offsets_.end(tokens_[j]);
                ++j;
                if (isWord(j, "as")) {
                    ++j;
                    if (!is(j, TokenType::IDENTIFIER)) return false;
                    name.alias = offsets_.text(tokens_[j]);
                    lastEnd = offsets_.end(tokens_[j]);
                    ++j;
                }
                st.names.push_back(std::move(name));
                st.lastNameEnd = lastEnd;
                if (is(j, TokenType::COMMA)) ++j;
                else if (!is(j, TokenType::RBRACE)) return false;
            }
            ++j;
            return !st.names.empty();  // `{}` is a parse error
        }

        bool ImportParser::parseFromPath(std::size_t& j, ImportStatement& st) const
        {
            if (!is(j, TokenType::FROM)) return false;
            ++j;
            return parsePath(j, st);
        }

        bool ImportParser::parsePath(std::size_t& j, ImportStatement& st) const
        {
            if (!is(j, TokenType::STRING_LITERAL)) return false;
            const std::string raw = offsets_.text(tokens_[j]);
            if (raw.size() < 2 || raw.front() != '"' || raw.back() != '"') return false;
            st.path = raw.substr(1, raw.size() - 2);
            st.pathToken = j;
            ++j;
            return true;
        }

        // Records the end, and the comments inside the statement or after it
        // on the same line (the lexer drops comments, so they're in the gaps).
        void ImportParser::finish(std::size_t semicolon, ImportStatement& st) const
        {
            st.lastToken = semicolon;
            st.end = offsets_.end(tokens_[semicolon]);
            for (std::size_t k = st.firstToken; k < st.lastToken; ++k) {
                if (hasComment(offsets_.slice(offsets_.end(tokens_[k]), offsets_.start(tokens_[k + 1])))) {
                    st.commentInside = true;
                    break;
                }
            }
            std::size_t lineEnd = content_.find('\n', st.end);
            if (lineEnd == std::string::npos) lineEnd = content_.size();
            std::string rest = content_.substr(st.end, lineEnd - st.end);
            while (!rest.empty() && (rest.back() == '\r' || rest.back() == ' ' || rest.back() == '\t')) rest.pop_back();
            const std::size_t first = rest.find_first_not_of(" \t");
            if (first == std::string::npos) return;
            rest = rest.substr(first);
            const bool lineComment = rest.compare(0, 2, "//") == 0;
            const bool blockComment = rest.compare(0, 2, "/*") == 0 && rest.size() >= 4
                && rest.compare(rest.size() - 2, 2, "*/") == 0 && rest.find("*/") == rest.size() - 2;
            if (lineComment || blockComment) st.trailingComment = rest;
            else st.codeAfter = true;
        }
    }

    std::vector<ImportStatement> scanImports(const std::vector<token::Token>& tokens, const std::string& content)
    {
        std::vector<ImportStatement> out;
        const ImportParser parser(tokens, content);
        for (std::size_t i = 0; i < tokens.size(); ++i) {
            if (tokens[i].type != TokenType::IMPORT) continue;
            if (auto st = parser.parseAt(i)) {
                i = st->lastToken;
                out.push_back(std::move(*st));
            }
        }
        return out;
    }

    std::vector<ImportedPath> scanImportedPaths(const std::vector<token::Token>& tokens, const std::string& content)
    {
        std::vector<ImportedPath> out;
        const ImportParser parser(tokens, content);
        for (std::size_t i = 0; i < tokens.size(); ++i) {
            ImportStatement st;
            std::size_t next = i + 1;
            if (tokens[i].type == TokenType::IMPORT && parser.parseBody(next, st) && !st.isLibrary()) {
                out.push_back({st.path, st.pathToken});
            }
        }
        return out;
    }

    std::vector<std::string> importedPathsIn(const std::string& content)
    {
        constexpr std::string_view keyword = "import";
        std::vector<std::string> out;
        for (std::size_t at = content.find(keyword); at != std::string::npos; at = content.find(keyword, at + 1)) {
            if (at > 0 && (std::isalnum(static_cast<unsigned char>(content[at - 1])) || content[at - 1] == '_')) continue;
            const std::size_t open = content.find_first_of("\";", at + keyword.size());
            if (open == std::string::npos || content[open] != '"') continue;
            const std::size_t close = content.find_first_of("\"\n", open + 1);
            if (close != std::string::npos && content[close] == '"') out.push_back(content.substr(open + 1, close - open - 1));
        }
        return out;
    }
}
