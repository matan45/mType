#include "SourceSegmenter.hpp"

#include <algorithm>

namespace mtype::lsp::utils
{
    namespace
    {
        bool startsWith(std::string_view line, std::size_t i, char first, char second)
        {
            return i + 1 < line.size() && line[i] == first && line[i + 1] == second;
        }

        bool isBlank(char c)
        {
            return c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v';
        }

        void appendSegment(std::vector<Segment>& segments, SegmentKind kind,
                           std::size_t start, std::size_t length)
        {
            if (!segments.empty() && segments.back().kind == kind)
            {
                segments.back().length += length;
                return;
            }
            segments.push_back(Segment{kind, start, length});
        }

        std::string_view withoutCarriageReturn(std::string_view line)
        {
            return !line.empty() && line.back() == '\r' ? line.substr(0, line.size() - 1) : line;
        }

        // Feeds `text[from, to)` line by line; false as soon as `stop()` holds
        // after a line, true when the range ran out first.
        template <typename Stop>
        bool feedLines(SourceSegmenter& segmenter, std::string_view text,
                       std::size_t from, std::size_t to, Stop stop)
        {
            while (from < to)
            {
                const std::size_t newline = text.find('\n', from);
                const std::size_t end = newline == std::string_view::npos || newline >= to ? to : newline;
                segmenter.scanLine(withoutCarriageReturn(text.substr(from, end - from)));
                if (stop())
                {
                    return false;
                }
                from = end == to ? to : end + 1;
            }
            return true;
        }
    }

    SegmentKind segmentKindAt(std::string_view text, std::size_t offset)
    {
        offset = std::min(offset, text.size());
        std::size_t caretLineStart = 0;
        if (offset > 0)
        {
            if (const std::size_t newline = text.rfind('\n', offset - 1); newline != std::string_view::npos)
            {
                caretLineStart = newline + 1;
            }
        }

        SourceSegmenter segmenter;
        feedLines(segmenter, text, 0, caretLineStart, [] { return false; });
        const std::size_t caretLine = segmenter.linesScanned();
        segmenter.scanLine(withoutCarriageReturn(text.substr(caretLineStart, offset - caretLineStart)));

        const SegmentKind kind = segmenter.kindAtEnd();
        if (kind != SegmentKind::String || !segmenter.innermostOpenedBefore(caretLine))
        {
            return kind;
        }
        // Opened on an earlier line: a real multi-line literal only if the
        // rest of the text closes it.
        const std::size_t depth = segmenter.depth();
        segmenter.markLowWater();
        const bool neverClosed = feedLines(segmenter, text, offset, text.size(),
                                           [&] { return segmenter.lowWater() < depth; });
        return neverClosed ? SegmentKind::Code : SegmentKind::String;
    }

    LineScan SourceSegmenter::scanLine(std::string_view line)
    {
        LineScan scan;
        scan.startsIn = region();
        lineComment_ = false;

        std::size_t i = 0;
        while (i < line.size())
        {
            const std::size_t start = i;
            SegmentKind kind = SegmentKind::Code;
            if (stack_.empty())
            {
                i = stepCode(line, i, kind);
            }
            else
            {
                // A character's kind is decided before the step, so a closing
                // quote or `*/` belongs to the literal or comment it ends.
                kind = insideKind();
                i = stepInside(line, i);
            }
            appendSegment(scan.segments, kind, start, i - start);
        }

        scan.endsIn = region();
        ++linesScanned_;
        return scan;
    }

    Region SourceSegmenter::region() const
    {
        if (stack_.empty())
        {
            return Region::Code;
        }
        return stack_.front().frame == Frame::BlockComment ? Region::BlockComment : Region::String;
    }

    SegmentKind SourceSegmenter::insideKind() const
    {
        return region() == Region::BlockComment ? SegmentKind::Comment : SegmentKind::String;
    }

    SegmentKind SourceSegmenter::kindAtEnd() const
    {
        if (lineComment_)
        {
            return SegmentKind::Comment;
        }
        if (stack_.empty())
        {
            return SegmentKind::Code;
        }
        switch (stack_.back().frame)
        {
        case Frame::InterpExpr:
            return SegmentKind::Code;
        case Frame::BlockComment:
            return SegmentKind::Comment;
        case Frame::String:
        case Frame::InterpText:
            break;
        }
        return SegmentKind::String;
    }

    bool SourceSegmenter::innermostOpenedBefore(std::size_t line) const
    {
        return !stack_.empty() && stack_.back().line < line;
    }

    void SourceSegmenter::push(Frame frame)
    {
        stack_.push_back(Entry{frame, 0, linesScanned_});
    }

    void SourceSegmenter::pop()
    {
        stack_.pop_back();
        lowWater_ = std::min(lowWater_, stack_.size());
    }

    std::size_t SourceSegmenter::stepCode(std::string_view line, std::size_t i, SegmentKind& kind)
    {
        if (startsWith(line, i, '/', '/'))
        {
            kind = SegmentKind::Comment;
            lineComment_ = true;
            return line.size();
        }
        if (startsWith(line, i, '/', '*'))
        {
            kind = SegmentKind::Comment;
            push(Frame::BlockComment);
            return i + 2;
        }
        if (startsWith(line, i, '$', '"'))
        {
            kind = SegmentKind::String;
            push(Frame::InterpText);
            return i + 2;
        }
        if (line[i] == '"')
        {
            kind = SegmentKind::String;
            push(Frame::String);
            return i + 1;
        }
        kind = SegmentKind::Code;
        return i + 1;
    }

    std::size_t SourceSegmenter::stepInside(std::string_view line, std::size_t i)
    {
        switch (stack_.back().frame)
        {
        case Frame::BlockComment:
            if (startsWith(line, i, '*', '/'))
            {
                pop();
                return i + 2;
            }
            return i + 1;
        case Frame::String:
        case Frame::InterpText:
            return stepString(line, i);
        case Frame::InterpExpr:
            return stepHole(line, i);
        }
        return i + 1;
    }

    std::size_t SourceSegmenter::stepString(std::string_view line, std::size_t i)
    {
        const char c = line[i];
        if (c == '\\')
        {
            // A backslash at the end of a line escapes the line break; the
            // literal continues on the next line either way.
            return i + 2 < line.size() ? i + 2 : line.size();
        }
        if (c == '"')
        {
            pop();
        }
        else if (c == '{' && stack_.back().frame == Frame::InterpText)
        {
            push(Frame::InterpExpr);
        }
        return i + 1;
    }

    std::size_t SourceSegmenter::stepHole(std::string_view line, std::size_t i)
    {
        // Inside `{...}` of an interpolated string the lexer reads normal code,
        // so nested literals and comments must be tracked to find the real end.
        if (startsWith(line, i, '/', '/'))
        {
            lineComment_ = true;
            return line.size();
        }
        if (startsWith(line, i, '/', '*'))
        {
            push(Frame::BlockComment);
            return i + 2;
        }
        if (startsWith(line, i, '$', '"'))
        {
            push(Frame::InterpText);
            return i + 2;
        }

        Entry& hole = stack_.back();
        const char c = line[i];
        if (c == '"')
        {
            push(Frame::String);
        }
        else if (c == '{')
        {
            ++hole.braceDepth;
        }
        else if (c == '}')
        {
            if (hole.braceDepth == 0)
            {
                pop();
            }
            else
            {
                --hole.braceDepth;
            }
        }
        return i + 1;
    }

    char firstCodeChar(std::string_view line, const LineScan& scan)
    {
        for (const Segment& segment : scan.segments)
        {
            if (segment.kind != SegmentKind::Code)
            {
                continue;
            }
            for (std::size_t i = segment.start; i < segment.start + segment.length; ++i)
            {
                if (!isBlank(line[i]))
                {
                    return line[i];
                }
            }
        }
        return '\0';
    }

    char lastCodeChar(std::string_view line, const LineScan& scan)
    {
        for (auto it = scan.segments.rbegin(); it != scan.segments.rend(); ++it)
        {
            if (it->kind != SegmentKind::Code)
            {
                continue;
            }
            for (std::size_t i = it->start + it->length; i > it->start; --i)
            {
                if (!isBlank(line[i - 1]))
                {
                    return line[i - 1];
                }
            }
        }
        return '\0';
    }
}
