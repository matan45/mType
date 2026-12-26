#pragma once

#include "LSPTypes.hpp"
#include "../../../mType/token/Token.hpp"
#include "../../../mType/token/TokenType.hpp"

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace mtype::lsp::utils
{
    // MYT-430 / MYT-441 — byte offsets of tokens in the text they were lexed
    // from, and back to 0-based positions. Columns count bytes, as everywhere
    // in the server, except where toUtf16 / fromUtf16 say otherwise (MYT-756:
    // what the protocol counts; WireColumns). A token's location is 1-based
    // (line, column); its `length` is exact except for a STRING_LITERAL,
    // whose length is its UNESCAPED value's (TokenFactory::createStringToken),
    // so its end is found in the source: the next unescaped `"` after the
    // opening one. Borrows `text`, which must outlive it.
    class TokenOffsets
    {
    public:
        static constexpr std::size_t npos = static_cast<std::size_t>(-1);

        explicit TokenOffsets(const std::string& text) : text_(text)
        {
            lineStarts_.push_back(0);
            for (std::size_t i = 0; i < text.size(); ++i) {
                if (text[i] == '\n') lineStarts_.push_back(i + 1);
                else if (static_cast<unsigned char>(text[i]) >= 0x80) isAscii_ = false;
            }
        }

        // Offset of the token's first character, or npos.
        std::size_t start(const token::Token& tok) const
        {
            const int line = tok.location.getLine() - 1;
            const int col = tok.location.getColumn() - 1;
            if (line < 0 || col < 0 || static_cast<std::size_t>(line) >= lineStarts_.size()) return npos;
            const std::size_t offset = lineStarts_[static_cast<std::size_t>(line)] + static_cast<std::size_t>(col);
            return offset <= text_.size() ? offset : npos;
        }

        // Offset just past the token's last character, or npos. An
        // interpolated string without holes (`$"abc"`) lexes as a
        // STRING_LITERAL located at the `$`.
        std::size_t end(const token::Token& tok) const
        {
            std::size_t begin = start(tok);
            if (begin == npos) return npos;
            if (tok.type == token::TokenType::STRING_LITERAL && begin + 1 < text_.size()
                && text_[begin] == '$' && text_[begin + 1] == '"') {
                ++begin;
            }
            if (tok.type != token::TokenType::STRING_LITERAL || begin >= text_.size() || text_[begin] != '"') {
                return begin + tok.length <= text_.size() ? begin + tok.length : npos;
            }
            for (std::size_t i = begin + 1; i < text_.size(); ++i) {
                if (text_[i] == '\\') ++i;
                else if (text_[i] == '"') return i + 1;
            }
            return text_.size();
        }

        // The token's source text ("" when it can't be located).
        std::string text(const token::Token& tok) const
        {
            return slice(start(tok), end(tok));
        }

        // The text in [begin, end) ("" for an empty or invalid range).
        std::string slice(std::size_t begin, std::size_t end) const
        {
            if (begin == npos || end == npos || end <= begin || end > text_.size()) return {};
            return text_.substr(begin, end - begin);
        }

        // The 0-based position of `offset` (clamped to the text).
        Position positionOf(std::size_t offset) const
        {
            if (offset > text_.size()) offset = text_.size();
            const auto next = std::upper_bound(lineStarts_.begin(), lineStarts_.end(), offset);
            const auto line = static_cast<std::size_t>(next - lineStarts_.begin()) - 1;
            Position p;
            p.line = static_cast<int>(line);
            p.character = static_cast<int>(offset - lineStarts_[line]);
            return p;
        }

        int lineCount() const { return static_cast<int>(lineStarts_.size()); }

        // A 0-based line without its line feed; empty when there is none.
        std::string_view lineText(int line) const
        {
            if (line < 0 || static_cast<std::size_t>(line) >= lineStarts_.size()) return {};
            const std::size_t next = static_cast<std::size_t>(line) + 1;
            const std::size_t begin = lineStarts_[next - 1];
            const std::size_t end = next < lineStarts_.size() ? lineStarts_[next] - 1 : text_.size();
            return std::string_view(text_).substr(begin, end - begin);
        }

        // Behind the last character of a 0-based line; column 0 when there is none.
        Position endOfLine(int line) const
        {
            Position p;
            p.line = line;
            p.character = 0;
            if (line < 0 || static_cast<std::size_t>(line) >= lineStarts_.size()) return p;
            p.character = static_cast<int>(lineText(line).size());
            return p;
        }

        // The same place with its column in UTF-16 units. A column behind the
        // end of the line stays as far behind it, here and in fromUtf16.
        Position toUtf16(Position p) const
        {
            if (isAscii_) return p;
            const std::string_view line = lineText(p.line);
            const int bytes = std::min(p.character, static_cast<int>(line.size()));
            int units = 0;
            for (int i = 0; i < bytes; ++i) units += utf16Units(line[static_cast<std::size_t>(i)]);
            if (bytes > 0) p.character += units - bytes;
            return p;
        }

        Position fromUtf16(Position p) const
        {
            if (isAscii_) return p;
            const std::string_view line = lineText(p.line);
            std::size_t bytes = 0;
            int units = 0;
            // Up to the first byte of the character at the column.
            while (bytes < line.size() && (units < p.character || utf16Units(line[bytes]) == 0)) {
                units += utf16Units(line[bytes++]);
            }
            if (p.character > 0) p.character = static_cast<int>(bytes) + std::max(0, p.character - units);
            return p;
        }

    private:
        // Of the character that starts with `byte`; 0 for its other bytes.
        static int utf16Units(char byte)
        {
            const auto value = static_cast<unsigned char>(byte);
            if ((value & 0xC0) == 0x80) return 0;
            return value >= 0xF0 ? 2 : 1;
        }

        const std::string& text_;
        std::vector<std::size_t> lineStarts_;
        bool isAscii_ = true;
    };
}
