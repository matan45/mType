#include "CodeLensHandler.hpp"
#include "../utils/LSPUtils.hpp"
#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/InterfaceNode.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include <algorithm>
#include <sstream>
#include <string_view>
#include <unordered_map>

namespace mtype::lsp {

namespace {

struct LocalLensSymbol {
    std::string name;
    int line;
    int column;
};

int toLspLine(const errors::SourceLocation& loc) {
    return std::max(0, loc.getLine() - 1);
}

int toLspColumn(const errors::SourceLocation& loc) {
    return std::max(0, loc.getColumn() - 1);
}

int findNameColumn(const Document& doc,
                   const std::string& name,
                   int line,
                   int fallbackColumn) {
    const std::string_view text = doc.tokenOffsets ? doc.tokenOffsets->lineText(line) : std::string_view{};
    if (text.empty()) {
        return fallbackColumn;
    }

    auto start = static_cast<std::size_t>(std::max(0, fallbackColumn));
    auto pos = text.find(name, start);
    if (pos == std::string_view::npos) {
        pos = text.find(name);
    }
    return pos == std::string_view::npos ? fallbackColumn : static_cast<int>(pos);
}

std::vector<LocalLensSymbol> collectLocalLensSymbols(const Document* doc) {
    std::vector<LocalLensSymbol> symbols;
    if (!doc || !doc->isParsed || doc->ast.empty()) {
        return symbols;
    }

    auto* program = dynamic_cast<ast::nodes::statements::ProgramNode*>(doc->ast[0].get());
    if (!program) {
        return symbols;
    }

    for (const auto& statement : program->getStatements()) {
        ast::ASTNode* node = statement.get();
        if (!node) {
            continue;
        }

        if (auto* cls = dynamic_cast<ast::nodes::classes::ClassNode*>(node)) {
            const int line = toLspLine(cls->getLocation());
            const int fallbackColumn = toLspColumn(cls->getLocation());
            symbols.push_back(LocalLensSymbol{
                cls->getClassName(),
                line,
                findNameColumn(*doc, cls->getClassName(), line, fallbackColumn)
            });
        } else if (auto* iface = dynamic_cast<ast::nodes::classes::InterfaceNode*>(node)) {
            const int line = toLspLine(iface->getLocation());
            const int fallbackColumn = toLspColumn(iface->getLocation());
            symbols.push_back(LocalLensSymbol{
                iface->getName(),
                line,
                findNameColumn(*doc, iface->getName(), line, fallbackColumn)
            });
        }
    }

    return symbols;
}

std::string maskCommentsAndStrings(const std::string& content) {
    std::string masked = content;
    enum class State {
        Code,
        LineComment,
        BlockComment,
        String
    };

    State state = State::Code;
    char quote = '\0';

    for (std::size_t i = 0; i < masked.size(); ++i) {
        char c = masked[i];

        switch (state) {
            case State::Code:
                if (c == '/' && i + 1 < masked.size() && masked[i + 1] == '/') {
                    masked[i] = ' ';
                    masked[i + 1] = ' ';
                    ++i;
                    state = State::LineComment;
                } else if (c == '/' && i + 1 < masked.size() && masked[i + 1] == '*') {
                    masked[i] = ' ';
                    masked[i + 1] = ' ';
                    ++i;
                    state = State::BlockComment;
                } else if (c == '"' || c == '\'') {
                    quote = c;
                    masked[i] = ' ';
                    state = State::String;
                }
                break;

            case State::LineComment:
                if (c == '\n' || c == '\r') {
                    state = State::Code;
                } else {
                    masked[i] = ' ';
                }
                break;

            case State::BlockComment:
                if (c == '*' && i + 1 < masked.size() && masked[i + 1] == '/') {
                    masked[i] = ' ';
                    masked[i + 1] = ' ';
                    ++i;
                    state = State::Code;
                } else if (c != '\n' && c != '\r') {
                    masked[i] = ' ';
                }
                break;

            case State::String:
                if (c == '\\' && i + 1 < masked.size()) {
                    masked[i] = ' ';
                    if (masked[i + 1] != '\n' && masked[i + 1] != '\r') {
                        masked[i + 1] = ' ';
                    }
                    ++i;
                } else if (c == quote) {
                    masked[i] = ' ';
                    state = State::Code;
                } else if (c != '\n' && c != '\r') {
                    masked[i] = ' ';
                }
                break;
        }
    }

    return masked;
}

// Where the text, comments and strings left out, has the names of the
// symbols. Reads it once for all of them.
std::unordered_map<std::string, std::vector<Location>> findUsages(const Document& doc,
                                                                  const std::vector<LocalLensSymbol>& symbols) {
    std::unordered_map<std::string, std::vector<Location>> usages;
    for (const auto& symbol : symbols) usages[symbol.name];

    std::istringstream stream(maskCommentsAndStrings(doc.content));
    std::string line;
    for (int lineNum = 0; std::getline(stream, line); ++lineNum) {
        utils::forEachWord(line, [&](std::size_t start, const std::string& word) {
            const auto usage = usages.find(word);
            if (usage == usages.end()) return;
            Location loc;
            loc.uri = doc.uri;
            loc.range.start = Position{lineNum, static_cast<int>(start)};
            loc.range.end = Position{lineNum, static_cast<int>(start + word.size())};
            usage->second.push_back(loc);
        });
    }
    return usages;
}

CodeLens lensFor(const std::string& uri, const LocalLensSymbol& symbol, const std::vector<Location>& refLocations) {
    CodeLens lens;
    // Place range at start of line (character 0) so it renders above the declaration
    lens.range.start.line = symbol.line;
    lens.range.start.character = 0;
    lens.range.end.line = symbol.line;
    lens.range.end.character = 0;

    // mtype.showReferences runs in the client (MYT-667): the VS Code
    // extension registers it, the Java editor asks for the references.
    Command cmd;
    if (refLocations.size() == 1) {
        cmd.title = "1 reference";
    } else {
        cmd.title = std::to_string(refLocations.size()) + " references";
    }
    cmd.command = "mtype.showReferences"; // Use custom command that converts JSON to VS Code types

    // Build arguments: uri, position, locations
    // URIs go out as the client spelled them; it does its own decoding.
    json args = json::array();
    args.push_back(uri);

    json positionJson = {
        {"line", symbol.line},
        {"character", symbol.column}
    };
    args.push_back(positionJson);

    json locationsArray = json::array();
    for (const auto& loc : refLocations) {
        locationsArray.push_back(loc.toJson());
    }
    args.push_back(locationsArray);

    cmd.arguments = args;

    lens.command = cmd;
    return lens;
}

} // namespace

CodeLensHandler::CodeLensHandler(DocumentManager* docMgr)
    : documentManager_(docMgr) {}

std::vector<CodeLens> CodeLensHandler::handleCodeLens(const std::string& uri) {
    std::vector<CodeLens> lenses;

    auto doc = documentManager_->getDocument(uri);
    if (!doc) {
        return lenses;
    }

    const auto symbols = collectLocalLensSymbols(doc);
    const auto usages = findUsages(*doc, symbols);
    for (const auto& symbol : symbols) {
        std::vector<Location> refLocations = usages.at(symbol.name);
        refLocations.erase(std::remove_if(refLocations.begin(), refLocations.end(), [&symbol](const Location& usage) {
            return usage.range.start.line == symbol.line;  // the declaration
        }), refLocations.end());
        if (!refLocations.empty()) lenses.push_back(lensFor(uri, symbol, refLocations));
    }

    return lenses;
}

} // namespace mtype::lsp
