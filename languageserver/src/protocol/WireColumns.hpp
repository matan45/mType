#pragma once

#include "../utils/LSPTypes.hpp"
#include "../utils/TokenOffsets.hpp"

#include <memory>
#include <string>
#include <unordered_map>

namespace mtype::lsp {

class DocumentManager;

/**
 * MYT-756 — the columns in the messages of one request. The protocol counts a
 * column in UTF-16 units; tokens, AST and with them every handler count bytes.
 * So a message is converted where it enters and where it leaves the server,
 * and nowhere else.
 *
 * A position is each `{line, character}`, however deep. It is one of the text
 * of the document that the message names around it: by the `uri` beside it
 * or further out, or as a key in the `changes` of a WorkspaceEdit.
 */
class WireColumns {
public:
    explicit WireColumns(const DocumentManager& documents) : documents_(documents) {}

    /** The document that a request is about; "" for none. */
    static std::string documentOf(const json& params);

    /** From UTF-16 units to bytes. `uri` counts where the message names no document. */
    void receive(json& message, const std::string& uri);

    /** From bytes to UTF-16 units. */
    void send(json& message, const std::string& uri);

private:
    enum class Unit { Byte, Utf16 };

    void convert(json& message, const std::string& uri, Unit to);
    void convertPosition(json& position, const std::string& uri, Unit to);
    const utils::TokenOffsets* textOf(const std::string& uri);

    // Read for this message: an answer names files that are not open.
    struct ClosedFile {
        std::string text;
        utils::TokenOffsets offsets{text};
    };

    const DocumentManager& documents_;
    std::unordered_map<std::string, std::unique_ptr<ClosedFile>> closedFiles_;
};

} // namespace mtype::lsp
