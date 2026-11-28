#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace mtype::lsp::utils
{
    enum class SegmentKind : std::uint8_t { Code, String, Comment };

    // Lexical region at a line boundary.
    enum class Region : std::uint8_t { Code, String, BlockComment };

    struct Segment
    {
        SegmentKind kind;
        std::size_t start;
        std::size_t length;
    };

    struct LineScan
    {
        std::vector<Segment> segments;  // adjacent, in order, covering the whole line
        Region startsIn = Region::Code;
        Region endsIn = Region::Code;
    };

    /**
     * Splits source lines into code, string-literal and comment segments,
     * carrying lexical state from one line to the next, because block
     * comments and string literals may span lines.
     *
     * Mirrors the core lexer (mType/lexer/Lexer.cpp, Lexer_Tokens.cpp):
     * double-quoted strings where a backslash escapes the next character;
     * interpolated `$"..."` strings whose `{...}` holes are code that may hold
     * nested strings, comments and braces; `//` line comments; and block
     * comments, which do not nest. An interpolated string is reported as ONE
     * String segment, holes included. There are no single-quoted literals.
     *
     * Use one instance per pass over a document and feed it every line in
     * order, without the line terminator.
     */
    class SourceSegmenter
    {
    public:
        LineScan scanLine(std::string_view line);
        Region region() const;

        // MYT-533 — the lexical kind right after the last character fed: a
        // `//` comment opened on the current line is Comment, an
        // interpolation hole `{...}` is Code, otherwise the innermost open
        // literal or block comment decides (Code when none is open).
        SegmentKind kindAtEnd() const;

        // MYT-533 — for segmentKindAt's unterminated-literal rule: the number
        // of open frames, whether the innermost one opened on a line before
        // `line` (0-based, counting scanLine calls), and the fewest frames
        // left open by any close since markLowWater().
        std::size_t depth() const { return stack_.size(); }
        bool innermostOpenedBefore(std::size_t line) const;
        std::size_t linesScanned() const { return linesScanned_; }
        void markLowWater() { lowWater_ = stack_.size(); }
        std::size_t lowWater() const { return lowWater_; }

    private:
        enum class Frame : std::uint8_t { String, InterpText, InterpExpr, BlockComment };

        struct Entry
        {
            Frame frame;
            int braceDepth = 0;
            std::size_t line = 0;  // the scanLine call that opened it
        };

        SegmentKind insideKind() const;
        std::size_t stepCode(std::string_view line, std::size_t i, SegmentKind& kind);
        std::size_t stepInside(std::string_view line, std::size_t i);
        std::size_t stepString(std::string_view line, std::size_t i);
        std::size_t stepHole(std::string_view line, std::size_t i);
        void push(Frame frame);
        void pop();

        std::vector<Entry> stack_;  // empty == plain code
        bool lineComment_ = false;  // a `//` consumed the rest of the current line
        std::size_t linesScanned_ = 0;
        std::size_t lowWater_ = 0;
    };

    // MYT-533 — the lexical kind at byte `offset` of `text` (the character
    // before it decides, like an editor caret): Code, String or Comment.
    // Scans `text` from the start, lines split at '\n' with a trailing '\r'
    // dropped. A string or interpolated string that opened on an earlier line
    // and is never closed in the rest of `text` counts as Code: the lexer
    // rejects it, so a stray `"` doesn't turn the rest of the file into a
    // literal. An unterminated block comment stays Comment (the lexer reads
    // it to the end of the file). `offset` past the end is clamped.
    SegmentKind segmentKindAt(std::string_view text, std::size_t offset);

    // First / last non-blank character inside the line's Code segments, or '\0'.
    char firstCodeChar(std::string_view line, const LineScan& scan);
    char lastCodeChar(std::string_view line, const LineScan& scan);
}
