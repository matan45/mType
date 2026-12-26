#include "RenameHandler.hpp"

#include <algorithm>
#include <cctype>
#include <tuple>
#include <unordered_set>
#include <utility>

#include "NameAtCursor.hpp"
#include "ProgramNames.hpp"
#include "RenameConflicts.hpp"
#include "RenameScope.hpp"
#include "../../../mType/optimizer/passes/shared/AccessorNaming.hpp"
#include "../analysis/DeclarationAtCursor.hpp"
#include "../utils/LSPUtils.hpp"

namespace mtype::lsp {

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

namespace {

Range rangeOf(const token::Token& tok) {
    const Position from{tok.location.getLine() - 1, tok.location.getColumn() - 1};
    return Range{from, Position{from.line, from.character + static_cast<int>(tok.length)}};
}

void addEdits(const Document& doc, const std::vector<std::size_t>& tokens, const std::string& newName,
              std::vector<TextEdit>& edits) {
    for (const std::size_t index : tokens) {
        TextEdit edit;
        edit.range = rangeOf(doc.tokens[index]);
        edit.newText = newName;
        edits.push_back(std::move(edit));
    }
}

// Last position first, so a client that applies edits in array order does not
// shift later ranges: the LSP spec leaves that order open.
void sortFromTheEnd(std::vector<TextEdit>& edits) {
    std::sort(edits.begin(), edits.end(), [](const TextEdit& a, const TextEdit& b) {
        return std::tie(a.range.start.line, a.range.start.character) > std::tie(b.range.start.line, b.range.start.character);
    });
}

// Why a rename can't be asked for in the document; "" when it can.
std::string reasonAgainst(const Document* doc) {
    if (!doc) return "document not open";
    if (!doc->isParsed) return "document not yet parsed";
    // MYT-535 — the tokens end at a lexer error, and after any syntax error
    // the AST, which tells what a name means, is that of an earlier text.
    if (!doc->tokensCoverContent() || !doc->lastParseSucceeded) {
        return "cannot rename: this file has a syntax error; fix it first";
    }
    return "";
}

} // namespace

std::optional<std::size_t> RenameHandler::tokenAt(const std::string& uri, const Position& position,
                                                  std::string& error) const {
    const Document* doc = documentManager_->getDocument(uri);
    error = reasonAgainst(doc);
    if (!error.empty()) return std::nullopt;
    // A literal, keyword, operator or whitespace is no IDENTIFIER token:
    // exactly the cases to reject up front.
    const std::size_t index = analysis::identifierTokenAt(doc->tokens, position.line, position.character);
    const std::string name = index == analysis::kNoToken ? "" : utils::tokenText(doc, doc->tokens[index]);
    if (name.empty()) error = "cursor is not on a renameable identifier";
    else if (isReservedKeyword(name)) error = "cannot rename a reserved keyword";
    return error.empty() ? std::optional(index) : std::nullopt;
}

std::optional<RenameTarget> RenameHandler::targetAt(ProgramNames& names, const Document& doc, std::size_t token,
                                                    std::string& error) const {
    const auto target = renameTargetAt(names, doc, token, error);
    if (!target) return std::nullopt;
    if (target->kind == RenameTarget::Kind::Local
        && !callhier::classFilledByName(doc, target->use, target->name).empty()) {
        error = "cannot rename '" + target->name + "': the constructor fills the field of that name with it; rename the field";
        return std::nullopt;
    }
    if (isOfStandardLibrary(target->file)) {
        error = "cannot rename '" + target->name + "': it is declared in the standard library";
        return std::nullopt;
    }
    return target;
}

RenameHandler::PrepareResult RenameHandler::prepareRename(
    const std::string& uri,
    const Position& position,
    const CancellationToken& cancellation)
{
    PrepareResult res;
    const auto token = tokenAt(uri, position, res.error);
    if (!token) return res;
    const Document& doc = *documentManager_->getDocument(uri);
    ProgramNames names(*documentManager_, workspaceIndex_.get(), cancellation);
    res.range = rangeOf(doc.tokens[*token]);
    res.ok = targetAt(names, doc, *token, res.error).has_value();
    return res;
}

RenameHandler::RenameResult RenameHandler::rename(
    const std::string& uri,
    const Position& position,
    const std::string& newName,
    const CancellationToken& cancellation)
{
    RenameResult res;
    const auto token = tokenAt(uri, position, res.error);
    if (!token) return res;
    if (!isValidIdentifier(newName)) {
        res.error = "'" + newName + "' is not a valid identifier";
        return res;
    }
    if (isReservedKeyword(newName)) {
        res.error = "'" + newName + "' is a reserved keyword";
        return res;
    }
    ProgramNames names(*documentManager_, workspaceIndex_.get(), cancellation);
    const auto target = targetAt(names, *documentManager_->getDocument(uri), *token, res.error);
    if (!target) return res;
    if (newName == target->name) {
        res.ok = true;  // no-op rename, return empty edit
        return res;
    }

    WorkspaceEdit edit;
    RenameScope scope(names, *target, cancellation);
    if (!collectEdits(names, scope, newName, cancellation, edit, res.error)) return res;
    // A field takes the methods along that are generated from it.
    for (const auto& accessor : scope.accessors()) {
        namespace shared = optimizer::passes::shared;
        const bool isGetter = accessor.name == shared::getterName(target->name);
        const std::string newAccessor = isGetter ? shared::getterName(newName) : shared::setterName(newName);
        if (newAccessor == accessor.name) continue;  // of `age` and `Age`
        RenameScope calls(names, accessor, cancellation);
        if (!collectEdits(names, calls, newAccessor, cancellation, edit, res.error)) return res;
    }
    for (auto& [file, edits] : edit.changes) sortFromTheEnd(edits);
    res.edit = std::move(edit);
    res.ok = true;
    return res;
}

bool RenameHandler::collectEdits(ProgramNames& names, RenameScope& scope, const std::string& newName,
                                 const CancellationToken& cancellation, WorkspaceEdit& edit,
                                 std::string& error) const {
    RenameScope::Tokens tokens;
    if (!scope.collect(tokens, error)) return false;
    error = RenameConflicts(names, scope, newName, cancellation).find(tokens);
    if (!error.empty()) return false;
    for (const auto& [uri, found] : tokens) {
        addEdits(*documentManager_->getDocument(uri), found, newName, edit.changes[uri]);
    }
    return true;
}

} // namespace mtype::lsp
