#include "DefinitionHandler.hpp"
#include "../utils/UriUtils.hpp"
#include <cctype>

namespace mtype::lsp {

// Helper function to convert absolute file path to file:/// URI
static std::string pathToUri(const std::string& path) {
    // If it's already a URI (starts with file:///), return as-is
    if (path.find("file:///") == 0) {
        return path;
    }

    // An absolute Windows path (C:/...), with the drive letter in lower case.
    if (path.length() >= 2 && path[1] == ':') {
        std::string result = path;
        result[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(result[0])));
        return UriUtils::filePathToUri(result);
    }
    if (!path.empty() && path[0] == '/') {
        return UriUtils::filePathToUri(path);
    }
    return path;
}

std::optional<Location> DefinitionHandler::handleDefinition(const std::string& uri, const Position& position) {
    auto symbolLoc = documentManager_->findDefinition(uri, position.line, position.character);

    if (!symbolLoc) {
        return std::nullopt;
    }

    Location location;
    // Convert absolute path to file:/// URI
    location.uri = pathToUri(symbolLoc->uri);
    location.range.start.line = symbolLoc->line;
    location.range.start.character = symbolLoc->column;
    location.range.end.line = symbolLoc->line;
    location.range.end.character = symbolLoc->column;

    return location;
}

} // namespace mtype::lsp
