#include "ReferencesHandler.hpp"
#include "CallResolver.hpp"
#include "NameAtCursor.hpp"
#include "../analysis/ReferenceCandidates.hpp"
#include "../utils/LSPUtils.hpp"
#include "../../../mType/environment/registry/ClassRegistry.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <optional>
#include <regex>
#include <sstream>
#include <tuple>
#include <unordered_set>
#include <utility>

namespace mtype::lsp {

using namespace callhier;

namespace {

bool isWordBoundary(char c) {
    return !(std::isalnum(static_cast<unsigned char>(c)) || c == '_');
}

// The symbol at the cursor, as far as its own document tells. At most one of
// `declared`, `call` and `isType` is set; none is for a type parameter.
struct SymbolAtCursor {
    std::string name;                        // every reference has it in its text
    std::optional<ResolvedTarget> declared;  // the cursor is on its declaration
    AstPath call;                            // the cursor is on a call
    bool isType = false;                     // a class or interface

    bool isSearchable() const { return !name.empty() && (declared || !call.empty() || isType); }
};

bool isTypeName(const Document& doc, const std::string& name) {
    if (!doc.environment || !doc.symbolLocations.count(name)) return false;
    const auto classes = doc.environment->getClassRegistry();
    return (classes && classes->hasClass(name)) || doc.environment->findInterface(name) != nullptr;
}

SymbolAtCursor symbolAt(const Document& doc, const std::string& word, const Position& pos) {
    SymbolAtCursor symbol;
    symbol.name = word;
    symbol.declared = declarationAt(doc, pos);
    if (symbol.declared) return symbol;
    symbol.call = callAt(doc, pos, word);
    if (!symbol.call.empty()) {
        symbol.name = calledName(symbol.call);  // the class of `this(...)` and `super(...)`
    } else {
        symbol.isType = isTypeName(doc, word);  // its declaration, or e.g. `Foo foo;`
    }
    return symbol;
}

std::string keyOf(const ResolvedTarget& target) {
    const std::string kind = target.isStatic ? "static" : target.kind;
    return kind + "\x1f" + target.className + "\x1f" + target.name;
}

// What is searched for: `Foo.bar` and the methods that override it.
struct Targets {
    std::vector<ResolvedTarget> declarations;
    std::unordered_set<std::string> keys;  // of `declarations`
    std::string type;                      // a class or interface, "" for none

    void add(ResolvedTarget target) {
        if (keys.insert(keyOf(target)).second) declarations.push_back(std::move(target));
    }
};

Targets targetsOf(const SymbolAtCursor& symbol, const Document& doc, const CallResolver& resolver) {
    std::vector<ResolvedTarget> meant;
    if (symbol.declared) meant.push_back(*symbol.declared);
    if (symbol.isType) meant.push_back({kKindConstructor, symbol.name, "", false});
    if (!symbol.call.empty()) meant = resolver.resolve(doc, symbol.call);

    Targets targets;
    for (const auto& target : meant) {
        targets.add(target);
        if (target.kind == kKindConstructor) targets.type = target.className;
        // A static method is hidden, not overridden.
        if (target.kind != kKindMethod || target.isStatic) continue;
        for (const auto& below : resolver.overridesOf(target.className, target.name)) {
            targets.add({kKindMethod, below, target.name, false});
        }
    }
    return targets;
}

Location locationOf(const std::string& uri, const Range& range) {
    Location loc;
    loc.uri = uri;
    loc.range = range;
    return loc;
}

void appendCalls(const std::string& uri, const Document& doc, const std::string& name, const Targets& targets,
                 const CallResolver& resolver, std::vector<Location>& results) {
    forEachCall(doc, [&](const AstPath& call) {
        // The name first: resolving a call is what takes the time.
        if (calledName(call) != name) return;
        for (const auto& target : resolver.resolve(doc, call)) {
            if (!targets.keys.count(keyOf(target))) continue;
            results.push_back(locationOf(uri, callNameRange(doc, *call.back())));
            return;
        }
    });
}

// The name of every declaration that is a target.
void appendDeclarations(const std::string& uri, const Document& doc, const Targets& targets,
                        std::vector<Location>& results) {
    const auto types = collectTypes(&doc);
    for (const auto& target : targets.declarations) {
        if (target.kind == kKindFunction) {
            for (const auto* fn : collectFunctionsByName(&doc, target.name)) {
                results.push_back(locationOf(uri, nameTokenRange(&doc, fn->getLocation(), target.name)));
            }
        }
        if (target.kind != kKindMethod) continue;
        for (const auto& type : types) {
            if (type.name() != target.className) continue;
            for (const auto& method : collectMethodsByName(type, target.name)) {
                if (method.isStatic != target.isStatic) continue;
                results.push_back(locationOf(uri, nameTokenRange(&doc, method.location, target.name)));
            }
        }
    }
}

// Calls `visit(line, lineNumber, column)` for each whole word `name`.
template <typename Visit>
void forEachWord(const std::string& content, const std::string& name, Visit visit) {
    std::istringstream stream(content);
    std::string line;
    for (int lineNumber = 0; std::getline(stream, line); ++lineNumber) {
        for (std::size_t at = line.find(name); at != std::string::npos; at = line.find(name, at + 1)) {
            const std::size_t end = at + name.size();
            if (at > 0 && !isWordBoundary(line[at - 1])) continue;
            if (end < line.size() && !isWordBoundary(line[end])) continue;
            visit(line, lineNumber, at);
        }
    }
}

Location wordLocation(const std::string& uri, int line, std::size_t column, std::size_t length) {
    Range range;
    range.start = Position{line, static_cast<int>(column)};
    range.end = Position{line, static_cast<int>(column + length)};
    return locationOf(uri, range);
}

// Every place that names the type: type annotations, extends, implements,
// imports, `new Foo`, `Foo::`. Not the text of comments and strings, which a
// rename leaves alone too.
void appendTypeNames(const std::string& uri, const Document& doc, const std::string& name, bool includeDeclaration,
                     std::vector<Location>& results) {
    using token::TokenType;
    for (std::size_t i = 0; i < doc.tokens.size(); ++i) {
        const auto& token = doc.tokens[i];
        if (!utils::isNamed(doc, token, name)) continue;
        const auto before = i > 0 ? doc.tokens[i - 1].type : TokenType::END;
        const bool isDeclaration = before == TokenType::CLASS || before == TokenType::INTERFACE;
        if (includeDeclaration || !isDeclaration) results.push_back(locationOf(uri, tokenRange(token.location, name.size())));
    }
}

// Every whole word `name` in the text, for a name whose meaning is not known:
// the document does not parse, or it is a type parameter or a method that no
// class declares.
std::vector<Location> textualReferences(const std::string& uri, const Document& doc, const std::string& name,
                                         bool includeDeclaration) {
    std::vector<Location> refs;
    static const std::regex typeBefore(R"(\w+\s+$)");
    static const std::regex endAfter(R"(^\s*[;=])");
    forEachWord(doc.content, name, [&](const std::string& line, int lineNumber, std::size_t column) {
        if (!includeDeclaration && std::regex_search(line.substr(0, column), typeBefore)
            && std::regex_search(line.substr(column + name.size()), endAfter)) {
            return;
        }
        refs.push_back(wordLocation(uri, lineNumber, column, name.size()));
    });
    return refs;
}

// Variables by their scope, fields by their class; those of a local variable
// are all in its own document.
std::vector<Location> nameReferences(DocumentManager& documents, analysis::ReferenceCandidates& candidates,
                                     const Document& doc, const NameAtCursor& target, bool includeDeclaration,
                                     const CancellationToken& cancellation) {
    const std::string& name = target.name;
    std::vector<Location> refs;
    const auto append = [&](const Document& in, const std::string& uri, const std::vector<NameUse>& uses, bool isMeant) {
        for (const auto& use : uses) {
            if (!isMeant && !meansTheSame(use, target.use)) continue;
            if (use.isDeclaration && !includeDeclaration) continue;
            refs.push_back(locationOf(uri, tokenRange(in.tokens[use.token].location, name.size())));
        }
    };
    const bool isScriptVariable = !target.scriptVariableFile.empty();
    if (!isScriptVariable && target.use.kind != NameUse::Kind::Field) {
        append(doc, doc.uri, target.uses, false);
        return refs;
    }
    candidates.addFilesWith(name);
    if (isScriptVariable) candidates.addFile(target.scriptVariableFile);  // it may be outside of the workspace
    for (const auto& uri : candidates.uris()) {
        cancellation.throwIfCancelled();
        const Document& in = *documents.getDocument(uri);
        if (!analysis::mentions(in.content, name)) continue;
        append(in, uri, isScriptVariable ? usesOfScriptVariable(in, name, target.scriptVariableFile) : usesOf(in, name),
               isScriptVariable);
    }
    return refs;
}

// By document and position. The `Foo` of `new Foo()` is found as a call and as
// a type name: once is enough.
void sortAndDeduplicate(std::vector<Location>& locations) {
    const auto key = [](const Location& l) {
        return std::tie(l.uri, l.range.start.line, l.range.start.character, l.range.end.line, l.range.end.character);
    };
    std::sort(locations.begin(), locations.end(),
              [&key](const Location& a, const Location& b) { return key(a) < key(b); });
    locations.erase(std::unique(locations.begin(), locations.end(),
                                [&key](const Location& a, const Location& b) { return key(a) == key(b); }),
                    locations.end());
}

} // anonymous namespace

ReferencesHandler::ReferencesHandler(
    DocumentManager* docMgr,
    std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex)
    : documentManager_(docMgr)
    , workspaceIndex_(std::move(workspaceIndex))
{
}

std::vector<Location> ReferencesHandler::handleReferences(
    const std::string& uri,
    const Position& position,
    bool includeDeclaration,
    const CancellationToken& cancellation)
{
    const Document* doc = documentManager_->getDocument(uri);
    if (!doc) return {};
    const std::string word = documentManager_->getWordAtPosition(uri, position.line, position.character);
    if (word.empty()) return {};

    analysis::ReferenceCandidates candidates(*documentManager_, workspaceIndex_.get(), cancellation);
    if (const auto name = nameAtCursor(*documentManager_, *doc, word, position)) {
        auto refs = nameReferences(*documentManager_, candidates, *doc, *name, includeDeclaration, cancellation);
        sortAndDeduplicate(refs);
        return refs;
    }
    const SymbolAtCursor symbol = symbolAt(*doc, word, position);
    if (!symbol.isSearchable()) return textualReferences(uri, *doc, word, includeDeclaration);

    candidates.addFilesWith(symbol.name);
    const CallResolver resolver(*documentManager_, candidates.uris(),
                                workspaceIndex_ ? &workspaceIndex_->typeGraph() : nullptr);
    const Targets targets = targetsOf(symbol, *doc, resolver);
    // A method that no class declares, on a receiver of unknown type.
    if (targets.declarations.empty()) return textualReferences(uri, *doc, word, includeDeclaration);

    std::vector<Location> results;
    for (const auto& candidateUri : candidates.uris()) {
        cancellation.throwIfCancelled();
        const Document* candidate = documentManager_->getDocument(candidateUri);
        if (!candidate) continue;
        appendCalls(candidateUri, *candidate, symbol.name, targets, resolver, results);
        if (!targets.type.empty()) {
            appendTypeNames(candidateUri, *candidate, targets.type, includeDeclaration, results);
        }
        if (includeDeclaration) appendDeclarations(candidateUri, *candidate, targets, results);
    }
    sortAndDeduplicate(results);
    return results;
}

} // namespace mtype::lsp
