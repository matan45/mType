#pragma once

#include <cstddef>
#include <istream>
#include <optional>
#include <string>
#include <string_view>

namespace mtype::lsp {

struct MessageFrame
{
    enum class Status
    {
        Message,     // `content` is the body
        Malformed,   // `content` says what is wrong with the header
        EndOfStream  // the input ended, maybe inside a frame
    };

    Status status;
    std::string content;
};

// Splits the input into LSP base-protocol frames: a header block with a
// Content-Length, an empty line, then that many bytes (MYT-667).
//
// A header block without a usable length leaves its body unread, so the next
// header starts in the middle of a line. After a Malformed frame the reader
// skips to the next Content-Length it can find, wherever in a line it is.
class MessageReader
{
public:
    explicit MessageReader(std::istream& in) : in_(in) {}

    MessageFrame read();

private:
    // The Content-Length value in `line`, if it has that header.
    std::optional<std::string_view> lengthHeader(std::string_view line) const;
    MessageFrame readBody(std::size_t length);
    MessageFrame malformed(std::string reason);

    std::istream& in_;
    bool resynchronizing_ = false;
};

} // namespace mtype::lsp
