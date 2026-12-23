#include "MessageReader.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>

namespace mtype::lsp {

namespace
{
    constexpr std::string_view LENGTH_HEADER = "content-length:";
    // Far above any real document; a larger length is a corrupt header.
    constexpr std::size_t MAX_CONTENT_LENGTH = std::size_t{512} * 1024 * 1024;
    constexpr std::size_t READ_CHUNK = std::size_t{64} * 1024;

    std::string_view trimmed(std::string_view text)
    {
        const auto isSpace = [](char c) { return c == ' ' || c == '\t' || c == '\r'; };
        while (!text.empty() && isSpace(text.front())) text.remove_prefix(1);
        while (!text.empty() && isSpace(text.back())) text.remove_suffix(1);
        return text;
    }

    std::optional<std::size_t> parseLength(std::string_view value)
    {
        std::size_t length = 0;
        const char* end = value.data() + value.size();
        const auto [stop, error] = std::from_chars(value.data(), end, length);
        if (error != std::errc{} || stop != end || length == 0 || length > MAX_CONTENT_LENGTH)
        {
            return std::nullopt;
        }
        return length;
    }
}

MessageFrame MessageReader::read()
{
    std::string line;
    std::string value;
    bool hasLength = false;

    while (std::getline(in_, line))
    {
        if (!trimmed(line).empty())
        {
            if (const auto found = lengthHeader(line))
            {
                value = std::string(*found);
                hasLength = true;
            }
            continue;
        }
        if (hasLength)
        {
            const auto length = parseLength(value);
            return length ? readBody(*length) : malformed("invalid Content-Length '" + value + "'");
        }
        if (!resynchronizing_) return malformed("missing Content-Length header");
    }
    return {MessageFrame::Status::EndOfStream, ""};
}

std::optional<std::string_view> MessageReader::lengthHeader(std::string_view line) const
{
    // Header names are case-insensitive.
    std::string lower(line);
    std::transform(lower.begin(), lower.end(), lower.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    const std::size_t at = lower.rfind(LENGTH_HEADER);
    if (at == std::string::npos || (at != 0 && !resynchronizing_)) return std::nullopt;
    return trimmed(line.substr(at + LENGTH_HEADER.size()));
}

MessageFrame MessageReader::readBody(std::size_t length)
{
    resynchronizing_ = false;
    // In chunks, so a wrong length doesn't allocate what never arrives.
    std::string body;
    while (body.size() < length)
    {
        const std::size_t start = body.size();
        const std::size_t want = std::min(READ_CHUNK, length - start);
        body.resize(start + want);
        in_.read(body.data() + start, static_cast<std::streamsize>(want));
        if (static_cast<std::size_t>(in_.gcount()) < want) return {MessageFrame::Status::EndOfStream, ""};
    }
    return {MessageFrame::Status::Message, std::move(body)};
}

MessageFrame MessageReader::malformed(std::string reason)
{
    resynchronizing_ = true;
    return {MessageFrame::Status::Malformed, std::move(reason)};
}

} // namespace mtype::lsp
