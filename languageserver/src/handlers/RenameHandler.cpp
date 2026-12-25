#include "RenameHandler.hpp"

#include <algorithm>
#include <cctype>
#include <unordered_set>
#include <utility>

#include "CallResolver.hpp"
#include "NameAtCursor.hpp"
#include "../../../mType/token/TokenType.hpp"
#include "../analysis/DeclarationAtCursor.hpp"
#include "../analysis/TypeReferenceCollector.hpp"
#include "../utils/LSPUtils.hpp"

namespace mtype::lsp {

using Kind = RenameTarget::Kind;
using TT = token::TokenType;
using callhier::NameUse;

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

void setVariable(const Document& doc, RenameTarget& target) {
    target.kind = callhier::declaresScriptVariable(doc, target.name) ? Kind::ScriptVariable : Kind::Local;
    target.declaringFile = doc.uri;
}

// The same for the variable or field that the scopes find at the cursor.
bool setFromScope(const Document& doc, const callhier::NameAtCursor& found, RenameTarget& target) {
    if (!found.scriptVariableFile.empty()) {
        target.kind = Kind::ScriptVariable;
        target.declaringFile = found.scriptVariableFile;
        return true;
    }
    const auto& use = found.use;
    if (use.kind == NameUse::Kind::Unbound) return false;
    if (use.kind == NameUse::Kind::Field) {
        const auto it = doc.symbolLocations.find(use.owner + "." + target.name);
        if (it == doc.symbolLocations.end()) return false;
        target.kind = Kind::Member;
        target.declaringClass = use.owner;
        target.declaringFile = it->second.uri;
        return true;
    }
    target.kind = Kind::Local;
    target.declaringFile = doc.uri;
    // `while ((x = f()) != null) {}` declares `x` as a statement `x = f();`
    // does, but the scopes know only the latter: then all `x` are edited.
    const bool isClear = !use.isDeclaredWithoutType() || std::none_of(found.uses.begin(), found.uses.end(),
        [](const NameUse& other) { return other.kind == NameUse::Kind::Unbound; });
    if (isClear) target.use = use;
    return true;
}

// The names in `doc` that mean the target, in the order of the text.
std::vector<std::size_t> tokensToEdit(const Document& doc, const RenameTarget& target) {
    std::vector<std::size_t> tokens;
    if (isKnownByScope(doc, target)) {
        const bool isScriptVariable = target.kind == Kind::ScriptVariable;
        for (const auto& use : isScriptVariable ? callhier::usesOfScriptVariable(doc, target.name, target.declaringFile)
                                                : callhier::usesOf(doc, target.name)) {
            if (isScriptVariable || callhier::meansTheSame(use, *target.use)) tokens.push_back(use.token);
        }
        std::sort(tokens.begin(), tokens.end());
        return tokens;
    }
    std::unordered_set<std::size_t> variables;  // that hide a type, function or member
    if (doc.lastParseSucceeded && (target.kind == Kind::TopLevel || target.kind == Kind::Member)) {
        for (const auto& use : callhier::usesOf(doc, target.name)) {
            const bool isField = target.kind == Kind::Member && callhier::fillsFieldByName(doc, use, target.name);
            if (use.kind == NameUse::Kind::Variable && !isField) variables.insert(use.token);
        }
    }
    for (std::size_t i = 0; i < doc.tokens.size(); ++i) {
        if (!utils::isNamed(doc, doc.tokens[i], target.name) || variables.count(i)) continue;
        // `list.size()` has nothing to do with a variable `size`.
        if (target.kind != Kind::Member && isMemberPosition(previousType(doc, i))) continue;
        tokens.push_back(i);
    }
    return tokens;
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

    range = rangeOf(doc->tokens[index]);
    if (!findDeclaration(*doc, position, index, target)) {
        error = "cannot rename '" + target.name + "': its declaration was not found";
        return false;
    }
    if (target.use && callhier::fillsFieldByName(*doc, *target.use, target.name)) {
        error = "cannot rename '" + target.name + "': the constructor fills the field of that name with it; rename the field";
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
    const auto found = callhier::nameAtCursor(*documentManager_, doc, target.name, position);
    if (found && setFromScope(doc, *found, target)) return true;
    // On a declaration. The locations of symbols know one overload only.
    if (const auto declared = callhier::declarationAt(doc, position)) {
        target.kind = declared->className.empty() ? Kind::TopLevel : Kind::Member;
        target.declaringClass = declared->className;
        target.declaringFile = doc.uri;
        return true;
    }
    if (symbolOnLine(doc, doc.uri, doc.tokens[index].location.getLine() - 1, target)) return true;

    if (!doc.lastParseSucceeded) {  // a variable, as far as the last text that parsed tells
        const auto uses = callhier::usesOf(doc, target.name);
        const auto* use = callhier::useAt(doc, uses, position);
        if (use && use->kind == NameUse::Kind::Variable) {
            setVariable(doc, target);
            return true;
        }
    }
    if (const auto call = callhier::callAt(doc, position, target.name); !call.empty()) {
        const callhier::CallResolver resolver(*documentManager_, {doc.uri}, nullptr);
        if (calledSymbol(doc, resolver.resolve(doc, call), target)) return true;
    }
    if (const auto defined = documentManager_->findDefinition(doc.uri, position.line, position.character)) {
        return symbolOnLine(doc, defined->uri, defined->line, target);
    }

    const TT previous = previousType(doc, index);
    if (isMemberPosition(previous) || previous == TT::NEW || previous == TT::AT) return false;
    const TypeReferences names = TypeReferenceCollector::collect(doc.ast);
    if (!names.genericParams.count(target.name)) {
        target.declaringFile = callhier::importedVariableFile(*documentManager_, doc, target.name);
        target.kind = Kind::ScriptVariable;
        if (!target.declaringFile.empty()) return true;
        if (!names.valueNames.count(target.name)) return false;
    }
    setVariable(doc, target);
    return true;
}

std::vector<TextEdit> RenameHandler::editsIn(const Document& doc,
                                             const RenameTarget& target,
                                             const std::string& newName) const
{
    std::vector<TextEdit> edits;
    for (const std::size_t index : tokensToEdit(doc, target)) {
        TextEdit edit;
        edit.range = rangeOf(doc.tokens[index]);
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
