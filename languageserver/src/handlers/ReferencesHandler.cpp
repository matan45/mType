#include "ReferencesHandler.hpp"
#include "CallResolver.hpp"
#include "NameAtCursor.hpp"
#include "NameMeanings.hpp"
#include "ProgramNames.hpp"
#include "RenameTarget.hpp"
#include "internal/ImportAliases.hpp"
#include "../analysis/DeclarationAtCursor.hpp"
#include "../analysis/ScopeResolver.hpp"
#include "../imports/ImportStatements.hpp"
#include "../utils/LSPUtils.hpp"
#include "../../../mType/environment/registry/ClassRegistry.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <optional>
#include <regex>
#include <sstream>
#include <tuple>
#include <unordered_map>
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

// The type or function that an import names at the cursor, "" when it does not:
// `Foo` for both names of `import { Foo as Bar }` and for a use of `Bar`.
std::string importedName(const Document& doc, const std::string& word, NameMeaning::Kind meaning) {
    if (meaning == NameMeaning::Kind::Listed) return word;
    return meaning == NameMeaning::Kind::Alias ? internal::ImportAliases(doc).declaredName(word) : "";
}

SymbolAtCursor importedSymbol(const Document& doc, const std::string& name) {
    SymbolAtCursor symbol;
    symbol.name = name;
    symbol.isType = isTypeName(doc, name);
    if (!symbol.isType) symbol.declared = ResolvedTarget{kKindFunction, "", name, false};
    return symbol;
}

// What the calls of one document mean: one object for all of them.
class CallsOf {
public:
    CallsOf(const Document& doc, const CallResolver& resolver)
        : doc_(doc), resolver_(resolver), aliases_(doc), scopes_(doc.environment) {}

    // Calls resolve in the types that their document knows, where a class can
    // have the name that an import gives it.
    std::vector<ResolvedTarget> resolve(const AstPath& call) {
        auto targets = resolver_.resolve(doc_, call, scopes_);
        for (auto& target : targets) target.className = aliases_.declaredName(target.className);
        return targets;
    }

private:
    const Document& doc_;
    const CallResolver& resolver_;
    const internal::ImportAliases aliases_;
    analysis::ScopeResolver scopes_;
};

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
    if (!symbol.call.empty()) meant = CallsOf(doc, resolver).resolve(symbol.call);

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
    CallsOf calls(doc, resolver);
    forEachCall(doc, [&](const AstPath& call) {
        // The name first: resolving a call is what takes the time.
        if (calledName(call) != name) return;
        for (const auto& target : calls.resolve(call)) {
            if (!targets.keys.count(keyOf(target))) continue;
            results.push_back(locationOf(uri, callNameRange(doc, *call.back())));
            return;
        }
    });
}

// The name of every declaration that is a target.
void appendDeclarations(const std::string& uri, const Document& doc, const Targets& targets,
                        std::vector<Location>& results) {
    std::unordered_map<std::string, std::vector<const ResolvedTarget*>> methodsOf;  // by class
    for (const auto& target : targets.declarations) {
        if (target.kind == kKindMethod) methodsOf[target.className].push_back(&target);
        if (target.kind != kKindFunction) continue;
        for (const auto* fn : collectFunctionsByName(&doc, target.name)) {
            results.push_back(locationOf(uri, nameTokenRange(&doc, fn->getLocation(), target.name)));
        }
    }
    if (methodsOf.empty()) return;
    for (const auto& type : collectTypes(&doc)) {
        const auto methods = methodsOf.find(type.name());
        if (methods == methodsOf.end()) continue;
        for (const auto* target : methods->second) {
            for (const auto& method : collectMethodsByName(type, target->name)) {
                if (method.isStatic != target->isStatic) continue;
                results.push_back(locationOf(uri, nameTokenRange(&doc, method.location, target->name)));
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

// The places that name a type or function in an import, and the uses of the
// name that the import gives it: `Foo` and `Bar` in `import { Foo as Bar }`.
void appendImported(const std::string& uri, const Document& doc, const std::string& name, std::vector<Location>& results) {
    if (!doc.lastParseSucceeded) return;
    const auto append = [&](const std::string& spelled, NameMeaning::Kind kind) {
        for (const auto& meaning : meaningsOf(doc, spelled)) {
            if (meaning.kind != kind) continue;
            results.push_back(locationOf(uri, tokenRange(doc.tokens[meaning.token].location, spelled.size())));
        }
    };
    append(name, NameMeaning::Kind::Listed);
    for (const auto& import : imports::scanImports(doc.tokens, doc.content)) {
        for (const auto& listed : import.names) {
            if (listed.name == name && !listed.alias.empty()) append(listed.alias, NameMeaning::Kind::Alias);
        }
    }
}

// The places of the type parameter that the token `declaration` declares:
// another class or function has a `T` of its own.
std::vector<Location> typeParameterReferences(const Document& doc, const std::vector<NameMeaning>& meanings,
                                              std::size_t declaration, bool includeDeclaration) {
    std::vector<Location> refs;
    for (const auto& meaning : meanings) {
        if (meaning.kind != NameMeaning::Kind::TypeParameter || meaning.scope != declaration) continue;
        if (meaning.token == declaration && !includeDeclaration) continue;
        const auto& token = doc.tokens[meaning.token];
        refs.push_back(locationOf(doc.uri, tokenRange(token.location, token.length)));
    }
    return refs;
}

// Every whole word `name` in the text, for a name whose meaning is not known:
// the document does not parse, or it is a method that no class declares.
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

// The documents that can use the name: those of the programs with one of the
// `declaring` files; all of them when no such file is known.
std::vector<const Document*> documentsToSearch(ProgramNames& names, const ProgramNames::Files& declaring,
                                               const std::string& name) {
    if (declaring.empty()) return names.documents();
    const auto files = names.connectedWith(declaring, name);
    auto documents = names.documents();
    documents.erase(std::remove_if(documents.begin(), documents.end(), [&files](const Document* doc) {
        return !files.count(analysis::canonicalPath(doc->uri));
    }), documents.end());
    return documents;
}

// The file that declares what the cursor is on. None when its document doesn't
// tell.
ProgramNames::Files declaringFiles(ProgramNames& names, const Document& doc, const Position& pos) {
    const std::size_t token = analysis::identifierTokenAt(doc.tokens, pos.line, pos.character);
    if (!doc.lastParseSucceeded || token == analysis::kNoToken) return {};
    std::string ignored;
    const auto target = renameTargetAt(names, doc, token, ignored);
    return target ? ProgramNames::Files{target->file} : ProgramNames::Files{};
}

NameUse withoutAlias(const internal::ImportAliases& aliases, NameUse use) {
    use.owner = aliases.declaredName(use.owner);
    return use;
}

// Variables by their scope, fields by their class; those of a local variable
// are all in its own document.
std::vector<Location> nameReferences(ProgramNames& names, const Document& doc, const NameAtCursor& target,
                                     bool includeDeclaration, const CancellationToken& cancellation) {
    const std::string& name = target.name;
    const NameUse meant = withoutAlias(internal::ImportAliases(doc), target.use);
    std::vector<Location> refs;
    const auto append = [&](const Document& in, const std::vector<NameUse>& uses, bool isMeant) {
        const internal::ImportAliases aliases(in);
        for (const auto& use : uses) {
            if (!isMeant && !meansTheSame(withoutAlias(aliases, use), meant)) continue;
            if (use.isDeclaration && !includeDeclaration) continue;
            refs.push_back(locationOf(in.uri, tokenRange(in.tokens[use.token].location, name.size())));
        }
    };
    if (target.use.kind == NameUse::Kind::Variable && target.scriptVariableFile.empty()) {  // a local one
        append(doc, target.uses, false);
        return refs;
    }
    names.loadAllWith(name);
    const std::string file = analysis::canonicalPath(doc.uri);
    ProgramNames::Files variableFile;
    if (!target.scriptVariableFile.empty()) {
        variableFile = {analysis::canonicalPath(target.scriptVariableFile)};
    } else if (target.use.kind == NameUse::Kind::Unbound) {  // of a file that this one does not import
        variableFile = names.variableFiles(name, file);
    }
    if (variableFile.empty() && target.use.kind != NameUse::Kind::Field) {
        append(doc, target.uses, false);
        return refs;
    }
    const auto declaring = variableFile.empty() ? names.topLevelFiles(meant.owner, file) : variableFile;
    for (const auto* in : documentsToSearch(names, declaring, name)) {
        cancellation.throwIfCancelled();
        if (!analysis::mentions(in->content, name)) continue;
        if (variableFile.empty()) {
            append(*in, usesOf(*in, name), false);
        } else if (names.variableFiles(name, analysis::canonicalPath(in->uri)) == variableFile) {
            append(*in, usesOfScriptVariable(*in, name, variableFile.front()), true);
        }
    }
    return refs;
}

// Calls, type names and declarations. Null when nothing declares the symbol.
std::optional<std::vector<Location>> symbolReferences(DocumentManager& manager, const analysis::WorkspaceTypeGraph* graph,
                                                      const std::vector<const Document*>& documents,
                                                      const Document& doc, const SymbolAtCursor& symbol,
                                                      bool includeDeclaration, const CancellationToken& cancellation) {
    std::vector<std::string> uris;
    for (const auto* candidate : documents) uris.push_back(candidate->uri);
    const CallResolver resolver(manager, uris, graph);
    const Targets targets = targetsOf(symbol, doc, resolver);
    if (targets.declarations.empty()) return std::nullopt;

    std::vector<Location> results;
    const bool isTopLevel = !targets.type.empty() || targets.declarations.front().kind == kKindFunction;
    for (const auto* candidate : documents) {
        cancellation.throwIfCancelled();
        appendCalls(candidate->uri, *candidate, symbol.name, targets, resolver, results);
        if (!targets.type.empty()) {
            appendTypeNames(candidate->uri, *candidate, targets.type, includeDeclaration, results);
        }
        if (isTopLevel) appendImported(candidate->uri, *candidate, symbol.name, results);
        if (includeDeclaration) appendDeclarations(candidate->uri, *candidate, targets, results);
    }
    return results;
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

    // Nothing while the text does not parse.
    const auto meanings = doc->lastParseSucceeded ? meaningsOf(*doc, word) : std::vector<NameMeaning>{};
    const std::size_t token = analysis::identifierTokenAt(doc->tokens, position.line, position.character);
    const auto here = std::find_if(meanings.begin(), meanings.end(),
                                   [token](const NameMeaning& meaning) { return meaning.token == token; });
    if (here != meanings.end() && here->kind == NameMeaning::Kind::TypeParameter) {
        return typeParameterReferences(*doc, meanings, here->scope, includeDeclaration);
    }
    const std::string imported = here != meanings.end() ? importedName(*doc, word, here->kind) : "";
    ProgramNames names(*documentManager_, workspaceIndex_.get(), cancellation);
    ProgramNames::Files declaring;
    if (!imported.empty()) {
        names.loadAllWith(imported);
        declaring = names.topLevelFiles(imported, analysis::canonicalPath(doc->uri));
    }
    const bool isImported = !declaring.empty();  // and no script variable
    const auto name = isImported ? std::nullopt : nameAtCursor(*documentManager_, *doc, word, position);
    if (name) {
        auto refs = nameReferences(names, *doc, *name, includeDeclaration, cancellation);
        sortAndDeduplicate(refs);
        return refs;
    }
    const SymbolAtCursor symbol = isImported ? importedSymbol(*doc, imported) : symbolAt(*doc, word, position);
    if (!symbol.isSearchable()) return textualReferences(uri, *doc, word, includeDeclaration);

    if (!isImported) {
        names.loadAllWith(symbol.name);
        declaring = declaringFiles(names, *doc, position);
    }
    const auto documents = documentsToSearch(names, declaring, symbol.name);
    const auto* graph = workspaceIndex_ ? &workspaceIndex_->typeGraph() : nullptr;
    auto results = symbolReferences(*documentManager_, graph, documents, *doc, symbol, includeDeclaration, cancellation);
    // A method that no class declares, on a receiver of unknown type.
    if (!results) return textualReferences(uri, *doc, word, includeDeclaration);
    sortAndDeduplicate(*results);
    return std::move(*results);
}

} // namespace mtype::lsp
