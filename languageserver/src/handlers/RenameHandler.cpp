#include "RenameHandler.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <string_view>
#include <unordered_set>
#include <utility>

#include "CallResolver.hpp"
#include "../../../mType/ast/nodes/expressions/VariableNode.hpp"
#include "../../../mType/token/TokenType.hpp"
#include "../analysis/AstPositionIndex.hpp"
#include "../analysis/DeclarationAtCursor.hpp"
#include "../analysis/ScopeResolver.hpp"
#include "../analysis/TypeReferenceCollector.hpp"
#include "../utils/LSPUtils.hpp"

namespace mtype::lsp {

using Kind = RenameTarget::Kind;
using TT = token::TokenType;

RenameHandler::RenameHandler(DocumentManager* docMgr,
                             std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex)
    : documentManager_(docMgr)
    , workspaceIndex_(std::move(workspaceIndex))
{}

bool RenameHandler::isValidIdentifier(const std::string& s) {
    if (s.empty()) return false;
    unsigned char first = static_cast<unsigned char>(s[0]);
    if (first > 127) return false;
    if (!(std::isalpha(first) || first == '_')) return false;
    for (size_t i = 1; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c > 127) return false;
        if (!(std::isalnum(c) || c == '_')) return false;
    }
    return true;
}

bool RenameHandler::isReservedKeyword(const std::string& s) {
    // Mirrors mType/lexer/Lexer.cpp's keywords map. Duplicating ~30 strings
    // is preferable to pulling the lexer header into this translation unit
    // for a single check.
    static const std::unordered_set<std::string> kKeywords = {
        "function", "return", "if", "else", "while", "for", "do",
        "break", "continue", "switch", "case", "default",
        "int", "float", "bool", "string", "void", "object",
        "true", "false", "null",
        "class", "interface", "extends", "implements", "new",
        "static", "private", "public", "protected", "abstract",
        "final", "value", "constructor",
        "import", "from", "lib",
        "async", "await", "try", "catch", "throw", "finally",
        "isClassOf", "super", "this", "match", "annotation"
    };
    return kKeywords.count(s) > 0;
}

bool RenameHandler::isAsciiLine(const std::string& line) {
    for (unsigned char c : line) {
        if (c > 127) return false;
    }
    return true;
}

namespace {

// LSP counts a line in UTF-16 units, the lexer in bytes.
int utf16Length(std::string_view utf8) {
    int units = 0;
    for (const char c : utf8) {
        const auto byte = static_cast<unsigned char>(c);
        if ((byte & 0xC0) == 0x80) continue;  // not the first byte of its character
        units += byte >= 0xF0 ? 2 : 1;
    }
    return units;
}

Range rangeOf(const Document& doc, const token::Token& tok) {
    const auto columnInBytes = static_cast<std::size_t>(tok.location.getColumn() - 1);
    const std::size_t start = doc.tokenOffsets->start(tok);
    const Position from{tok.location.getLine() - 1,
                        utf16Length(std::string_view(doc.content).substr(start - columnInBytes, columnInBytes))};
    return Range{from, Position{from.line, from.character + static_cast<int>(tok.length)}};
}

// The type of the token before the `index`-th.
TT previousType(const Document& doc, std::size_t index) {
    return index > 0 ? doc.tokens[index - 1].type : TT::END;
}

bool isMemberPosition(TT previous) {
    return previous == TT::DOT || previous == TT::QUESTION_DOT || previous == TT::SCOPE;
}

// Fills `target` from the symbol of its name that `file` declares on `line`.
bool symbolOnLine(const Document& doc, const std::string& file, int line, RenameTarget& target) {
    for (const auto& [key, info] : doc.symbolLocations) {
        if (info.line != line || info.uri != file) continue;
        const std::size_t dot = key.find('.');
        const bool isMember = dot != std::string::npos;
        if ((isMember ? key.substr(dot + 1) : key) != target.name) continue;
        target.kind = isMember ? Kind::Member : Kind::TopLevel;
        target.declaringClass = isMember ? key.substr(0, dot) : "";
        target.declaringFile = info.uri;
        return true;
    }
    return false;
}

// The same for what a call means, when there is only one answer.
bool calledSymbol(const Document& doc, const std::vector<callhier::ResolvedTarget>& called, RenameTarget& target) {
    if (called.size() != 1) return false;
    const auto& symbol = called.front();
    const bool isMember = symbol.kind == callhier::kKindMethod;
    const auto it = doc.symbolLocations.find(isMember ? symbol.className + "." + symbol.name : target.name);
    if (it == doc.symbolLocations.end()) return false;
    target.kind = isMember ? Kind::Member : Kind::TopLevel;
    target.declaringClass = isMember ? symbol.className : "";
    target.declaringFile = it->second.uri;
    return true;
}

// Whether the `index`-th token is a variable that hides every other symbol of
// its name: a use that its scope binds, or its declaration.
bool isVariable(const Document& doc, std::size_t index, const std::string& name) {
    const auto& at = doc.tokens[index].location;
    const auto use = findPathTo(doc.ast, [&](const ast::ASTNode* node) {
        const auto* variable = dynamic_cast<const ast::nodes::expressions::VariableNode*>(node);
        return variable && variable->getName() == name && variable->getLocation().getLine() == at.getLine()
            && variable->getLocation().getColumn() == at.getColumn();
    });
    if (!use.empty()) return analysis::resolveScope(use, doc.environment).find(name) != nullptr;

    // `c ? f() : 0` has a name behind a `?` as well, but no `=`, `;`, ... behind it.
    static const std::unordered_set<TT> typeEnds = {TT::INT, TT::FLOAT, TT::BOOL, TT::STRING_TYPE, TT::IDENTIFIER,
                                                    TT::GREATER, TT::RBRACKET, TT::QUESTION};
    static const std::unordered_set<TT> nameEnds = {TT::ASSIGN, TT::SEMICOLON, TT::COMMA, TT::RPAREN, TT::COLON};
    return doc.lastParseSucceeded && typeEnds.count(previousType(doc, index)) > 0
        && index + 1 < doc.tokens.size() && nameEnds.count(doc.tokens[index + 1].type) > 0;
}

void setVariable(const Document& doc, RenameTarget& target) {
    target.kind = declaresScriptVariable(doc, target.name) ? Kind::ScriptVariable : Kind::Local;
    target.declaringFile = doc.uri;
}

} // namespace

bool RenameHandler::classifyTarget(const std::string& uri,
                                    const Position& position,
                                    RenameTarget& target,
                                    Range& range,
                                    std::string& error) const
{
    const Document* doc = documentManager_->getDocument(uri);
    if (!doc) {
        error = "document not open";
        return false;
    }
    if (!doc->isParsed) {
        error = "document not yet parsed";
        return false;
    }
    // MYT-535 — a lexer error leaves the document parsed (its last good AST)
    // but its tokens end at the error, so occurrences below it can't be found.
    if (!doc->tokensCoverContent()) {
        error = "cannot rename: a syntax error stops this file from being read to the end; fix it first";
        return false;
    }

    // A literal, keyword, operator or whitespace is no IDENTIFIER token:
    // exactly the cases to reject up front.
    const std::size_t index = analysis::identifierTokenAt(doc->tokens, position.line, position.character);
    target.name = index == analysis::kNoToken ? "" : utils::tokenText(doc, doc->tokens[index]);
    if (target.name.empty()) {
        error = "cursor is not on a renameable identifier";
        return false;
    }
    if (isReservedKeyword(target.name)) {
        error = "cannot rename a reserved keyword";
        return false;
    }

    // `position` counts UTF-16 units and the tokens bytes: on a line with
    // other than ASCII text the name found may be a wrong one.
    std::istringstream stream(doc->content);
    std::string line;
    for (int n = 0; std::getline(stream, line) && n < position.line; ++n) {}
    if (!isAsciiLine(line)) {
        error = "non-ASCII identifiers are not supported in v1";
        return false;
    }

    range = rangeOf(*doc, doc->tokens[index]);
    if (!findDeclaration(*doc, position, index, target)) {
        error = "cannot rename '" + target.name + "': its declaration was not found";
        return false;
    }
    if (isUnderLib(target.declaringFile)) {
        error = "cannot rename built-in symbol '" + target.name + "' (defined in lib/)";
        return false;
    }
    return true;
}

bool RenameHandler::findDeclaration(const Document& doc,
                                    const Position& position,
                                    std::size_t index,
                                    RenameTarget& target) const
{
    // On a declaration. The locations of symbols know one overload only.
    if (const auto declared = callhier::declarationAt(doc, position)) {
        target.kind = declared->className.empty() ? Kind::TopLevel : Kind::Member;
        target.declaringClass = declared->className;
        target.declaringFile = doc.uri;
        return true;
    }
    if (symbolOnLine(doc, doc.uri, doc.tokens[index].location.getLine() - 1, target)) return true;

    const TT previous = previousType(doc, index);
    if (!isMemberPosition(previous) && isVariable(doc, index, target.name)) {
        setVariable(doc, target);
        return true;
    }
    if (const auto call = callhier::callAt(doc, position, target.name); !call.empty()) {
        const callhier::CallResolver resolver(*documentManager_, {doc.uri}, nullptr);
        if (calledSymbol(doc, resolver.resolve(doc, call), target)) return true;
    }
    if (const auto found = documentManager_->findDefinition(doc.uri, position.line, position.character)) {
        return symbolOnLine(doc, found->uri, found->line, target);
    }

    if (isMemberPosition(previous) || previous == TT::NEW || previous == TT::AT) return false;
    const TypeReferences names = TypeReferenceCollector::collect(doc.ast);
    if (!names.genericParams.count(target.name)) {
        target.declaringFile = importedVariableFile(doc, target.name);
        target.kind = Kind::ScriptVariable;
        if (!target.declaringFile.empty()) return true;
        if (!names.valueNames.count(target.name)) return false;
    }
    setVariable(doc, target);
    return true;
}

std::string RenameHandler::importedVariableFile(const Document& doc, const std::string& name) const {
    const auto& files = doc.importSummary.files;
    analysis::ReferenceCandidates imports(*documentManager_, nullptr);
    imports.addFilesWith(name, {files.begin(), files.end()});
    for (const auto& uri : imports.uris()) {
        const bool isImported = uri != doc.uri && files.count(analysis::canonicalPath(uri)) > 0;
        if (isImported && declaresScriptVariable(*documentManager_->getDocument(uri), name)) return uri;
    }
    return "";
}

std::vector<TextEdit> RenameHandler::editsIn(const Document& doc,
                                             const RenameTarget& target,
                                             const std::string& newName) const
{
    std::vector<TextEdit> edits;
    for (std::size_t i = 0; i < doc.tokens.size(); ++i) {
        const auto& tok = doc.tokens[i];
        if (!utils::isNamed(doc, tok, target.name)) continue;
        // `list.size()` has nothing to do with a variable `size`.
        if (target.kind != Kind::Member && isMemberPosition(previousType(doc, i))) continue;
        TextEdit edit;
        edit.range = rangeOf(doc, tok);
        edit.newText = newName;
        edits.push_back(std::move(edit));
    }
    // Last position first, so a client that applies edits in array order
    // does not shift later ranges: the LSP spec leaves that order open.
    std::reverse(edits.begin(), edits.end());
    return edits;
}

RenameHandler::PrepareResult RenameHandler::prepareRename(
    const std::string& uri,
    const Position& position)
{
    PrepareResult res;
    RenameTarget target;
    res.ok = classifyTarget(uri, position, target, res.range, res.error);
    return res;
}

RenameHandler::RenameResult RenameHandler::rename(
    const std::string& uri,
    const Position& position,
    const std::string& newName,
    const CancellationToken& cancellation)
{
    RenameResult res;
    RenameTarget target;
    Range range;
    if (!classifyTarget(uri, position, target, range, res.error)) return res;
    if (!isValidIdentifier(newName)) {
        res.error = "'" + newName + "' is not a valid identifier";
        return res;
    }
    if (isReservedKeyword(newName)) {
        res.error = "'" + newName + "' is a reserved keyword";
        return res;
    }
    if (newName == target.name) {
        res.ok = true;  // no-op rename, return empty edit
        return res;
    }

    RenameScope scope(*documentManager_, workspaceIndex_.get(), target, cancellation);
    std::vector<std::string> uris;
    if (!scope.collect(uri, uris, res.error)) return res;
    for (const auto& edited : uris) {
        auto edits = editsIn(*documentManager_->getDocument(edited), target, newName);
        if (!edits.empty()) res.edit.changes[edited] = std::move(edits);
    }
    res.ok = true;
    return res;
}

} // namespace mtype::lsp
