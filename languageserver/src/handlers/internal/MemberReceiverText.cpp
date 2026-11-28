#include "MemberReceiverText.hpp"

#include <algorithm>
#include <cctype>
#include <utility>
#include <vector>

namespace mtype::lsp::internal
{
    namespace
    {
        constexpr std::size_t kNoMatch = std::string::npos;

        bool isIdentifierChar(char c)
        {
            return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
        }

        // Positions inside a "..." literal (backslash escapes honoured), so a
        // `)` in `foo("a)b")` doesn't close the group.
        std::vector<bool> stringLiteralMask(const std::string& text)
        {
            std::vector<bool> mask(text.size(), false);
            bool inString = false;
            for (std::size_t i = 0; i < text.size(); ++i) {
                if (!inString) {
                    inString = text[i] == '"';
                    mask[i] = inString;
                    continue;
                }
                mask[i] = true;
                if (text[i] == '\\' && i + 1 < text.size()) {
                    mask[++i] = true;
                } else if (text[i] == '"') {
                    inString = false;
                }
            }
            return mask;
        }

        // The `(` / `[` opening the group that closes at `close`.
        std::size_t openingBracket(const std::string& text, const std::vector<bool>& inString,
                                   std::size_t close)
        {
            int depth = 0;
            for (std::size_t i = close + 1; i-- > 0;) {
                if (inString[i]) continue;
                const char c = text[i];
                if (c == ')' || c == ']') {
                    ++depth;
                } else if ((c == '(' || c == '[') && --depth == 0) {
                    return i;
                }
            }
            return kNoMatch;
        }

        // The `<` opening generic arguments that close at `close`; only type
        // syntax may appear between them.
        std::size_t openingAngle(const std::string& text, std::size_t close)
        {
            int depth = 0;
            for (std::size_t i = close + 1; i-- > 0;) {
                const char c = text[i];
                if (c == '>') {
                    ++depth;
                } else if (c == '<') {
                    if (--depth == 0) return i;
                } else if (!isIdentifierChar(c) && c != ',' && c != ' ' && c != '[' && c != ']' && c != '?') {
                    return kNoMatch;
                }
            }
            return kNoMatch;
        }

        // Start of the chain segment ending at `end`: an identifier with its
        // trailing call / index groups (`get()`, `items[0]`, `Box<Int>()`),
        // or a lone parenthesised expression `(c ? a : b)`.
        std::size_t segmentStart(const std::string& text, const std::vector<bool>& inString,
                                 std::size_t end)
        {
            std::size_t pos = end;
            bool sawGroup = false;
            bool leftmostIsCall = false;
            while (pos > 0 && (text[pos - 1] == ')' || text[pos - 1] == ']')) {
                const std::size_t open = openingBracket(text, inString, pos - 1);
                if (open == kNoMatch) return kNoMatch;
                sawGroup = true;
                leftmostIsCall = text[open] == '(';
                pos = open;
            }
            bool sawGenerics = false;
            if (leftmostIsCall && pos > 0 && text[pos - 1] == '>') {
                pos = openingAngle(text, pos - 1);
                if (pos == kNoMatch) return kNoMatch;
                sawGenerics = true;
            }
            std::size_t start = pos;
            while (start > 0 && isIdentifierChar(text[start - 1])) --start;
            if (start != pos) return start;
            return sawGroup && !sawGenerics ? pos : kNoMatch;
        }

        // A `new` keyword (and spaces) right before `start`, folded in.
        std::size_t absorbNew(const std::string& text, std::size_t start)
        {
            std::size_t keywordEnd = start;
            while (keywordEnd > 0 && text[keywordEnd - 1] == ' ') --keywordEnd;
            if (keywordEnd == start || keywordEnd < 3) return start;
            if (text.compare(keywordEnd - 3, 3, "new") != 0) return start;
            if (keywordEnd > 3 && isIdentifierChar(text[keywordEnd - 4])) return start;
            return keywordEnd - 3;
        }

        std::size_t connectorLength(const std::string& text, std::size_t start)
        {
            if (start >= 2 && (text.compare(start - 2, 2, "?.") == 0 || text.compare(start - 2, 2, "::") == 0)) {
                return 2;
            }
            return start >= 1 && text[start - 1] == '.' ? 1 : 0;
        }

        std::size_t skipSpaceBack(const std::string& text, std::size_t pos)
        {
            while (pos > 0 && std::isspace(static_cast<unsigned char>(text[pos - 1]))) --pos;
            return pos;
        }
    }

    std::optional<OperatorBeforeCaret> memberOperatorBeforeCaret(const std::string& content,
                                                                 std::size_t caret)
    {
        std::size_t pos = std::min(caret, content.size());
        while (pos > 0 && isIdentifierChar(content[pos - 1])) --pos;  // the typed prefix
        pos = skipSpaceBack(content, pos);

        OperatorBeforeCaret op;
        std::size_t receiverEnd = 0;
        if (pos >= 2 && content.compare(pos - 2, 2, "::") == 0) {
            op.isStaticAccess = true;
            receiverEnd = pos - 2;
        } else if (pos >= 1 && content[pos - 1] == '.') {
            receiverEnd = pos - 1;
            if (receiverEnd > 0 && content[receiverEnd - 1] == '?') --receiverEnd;  // `foo?.`
        } else {
            return std::nullopt;
        }
        receiverEnd = skipSpaceBack(content, receiverEnd);
        op.receiverEndsInIdentifier = receiverEnd > 0 && isIdentifierChar(content[receiverEnd - 1]);
        return op;
    }

    std::optional<MemberOperatorMatch> findMemberOperator(
        std::string trimmed, const std::string& typedPrefix)
    {
        if (trimmed.length() >= 2 && trimmed.substr(trimmed.length() - 2) == "::") {
            const std::size_t pos = trimmed.length() - 2;
            return MemberOperatorMatch{ std::move(trimmed), pos, true };
        }
        if (!trimmed.empty() && trimmed.back() == '.') {
            const std::size_t pos = trimmed.length() - 1;
            return MemberOperatorMatch{ std::move(trimmed), pos, false };
        }
        if (typedPrefix.empty() || trimmed.length() <= typedPrefix.length()) {
            return std::nullopt;
        }
        std::string beforeTyped =
            trimmed.substr(0, trimmed.length() - typedPrefix.length());
        if (beforeTyped.length() >= 2
            && beforeTyped.substr(beforeTyped.length() - 2) == "::") {
            const std::size_t pos = beforeTyped.length() - 2;
            return MemberOperatorMatch{ std::move(beforeTyped), pos, true };
        }
        if (!beforeTyped.empty() && beforeTyped.back() == '.') {
            const std::size_t pos = beforeTyped.length() - 1;
            return MemberOperatorMatch{ std::move(beforeTyped), pos, false };
        }
        return std::nullopt;
    }

    std::string identifierBeforeOperator(const std::string& trimmed, std::size_t operatorPos)
    {
        std::size_t end = operatorPos;
        // Safe navigation (`foo?.bar`): the member operator is `?.`, so the
        // receiver identifier ends before the `?`, not the `.`.
        if (end > 0 && trimmed[end - 1] == '?') {
            --end;
        }
        std::size_t start = end;
        while (start > 0 && isIdentifierChar(trimmed[start - 1])) {
            --start;
        }
        return trimmed.substr(start, end - start);
    }

    MemberReceiver receiverBeforeOperator(const std::string& trimmed,
                                          std::size_t operatorPos,
                                          bool isStaticAccess)
    {
        MemberReceiver receiver;
        receiver.identifier = identifierBeforeOperator(trimmed, operatorPos);
        if (isStaticAccess) return receiver;

        std::size_t end = std::min(operatorPos, trimmed.size());
        if (end > 0 && trimmed[end - 1] == '?') --end;  // `foo?.`
        const auto inString = stringLiteralMask(trimmed);
        std::size_t start = end;
        for (;;) {
            const std::size_t segment = segmentStart(trimmed, inString, start);
            if (segment == kNoMatch) return receiver;
            start = segment;
            if (const std::size_t withNew = absorbNew(trimmed, start); withNew != start) {
                start = withNew;
                break;
            }
            const std::size_t connector = connectorLength(trimmed, start);
            if (connector == 0) break;
            start -= connector;
        }
        std::string chain = trimmed.substr(start, end - start);
        if (chain != receiver.identifier) receiver.chainText = std::move(chain);
        return receiver;
    }
}
