#include "RenameScope.hpp"

#include "CallResolver.hpp"
#include "../DocumentManager.hpp"
#include "../analysis/ImplicitObjectClass.hpp"
#include "../analysis/TypeReferenceCollector.hpp"
#include "../analysis/WorkspaceSymbolIndex.hpp"
#include "../utils/LSPUtils.hpp"
#include "../utils/UriUtils.hpp"
#include "../../../mType/ast/nodes/statements/AssignmentNode.hpp"

#include <algorithm>
#include <map>
#include <utility>

namespace mtype::lsp {

using Kind = RenameTarget::Kind;

namespace {

// The `Owner` of a symbol key "Owner.name"; "" for any other key.
std::string ownerIn(const std::string& key, const std::string& name) {
    const std::size_t dot = key.find('.');
    if (dot == std::string::npos || key.compare(dot + 1, std::string::npos, name) != 0) return "";
    return key.substr(0, dot);
}

bool sameFile(const std::string& a, const std::string& b) {
    return a == b || analysis::canonicalPath(a) == analysis::canonicalPath(b);
}

std::string ambiguous(const RenameTarget& target, const std::string& reason) {
    return "cannot rename '" + target.name + "': " + reason + " (rename manually to avoid ambiguous edits)";
}

// Declarations of a variable or parameter `name`: its token behind a type.
int variableDeclarations(const Document& doc, const std::string& name) {
    using TT = token::TokenType;
    int count = 0;
    for (std::size_t i = 1; i < doc.tokens.size(); ++i) {
        const auto& tok = doc.tokens[i];
        if (!utils::isNamed(doc, tok, name)) continue;
        switch (doc.tokens[i - 1].type) {
            case TT::INT:
            case TT::FLOAT:
            case TT::BOOL:
            case TT::STRING_TYPE:
            case TT::VOID:
            case TT::IDENTIFIER:
            case TT::FINAL:
                ++count;
                break;
            default:
                break;
        }
    }
    return count;
}

bool callsFunction(const Document& doc, const std::string& name, const callhier::CallResolver& resolver) {
    bool found = false;
    callhier::forEachCall(doc, [&](const callhier::AstPath& call) {
        if (found || callhier::calledName(call) != name) return;
        for (const auto& target : resolver.resolve(doc, call)) {
            found = found || (target.kind == callhier::kKindFunction && target.name == name);
        }
    });
    return found;
}

} // namespace

bool isUnderLib(const std::string& file) {
    std::string normalized = file;
    std::replace(normalized.begin(), normalized.end(), '\\', '/');
    return normalized.find("/lib/") != std::string::npos;
}

bool declaresScriptVariable(const Document& doc, const std::string& name) {
    const auto* program = callhier::getProgram(&doc);
    if (!program) return false;
    for (const auto& statement : program->getStatements()) {
        const auto* variable = dynamic_cast<const ast::nodes::statements::AssignmentNode*>(statement.get());
        // Without a type it writes a variable that is declared elsewhere.
        if (variable && variable->getVariableName() == name && variable->getVariableType() != value::ValueType::VOID) {
            return true;
        }
    }
    return false;
}

RenameScope::RenameScope(DocumentManager& documents, const analysis::WorkspaceSymbolIndex* index, RenameTarget target,
                         const CancellationToken& cancellation)
    : documents_(documents)
    , graph_(index ? &index->typeGraph() : nullptr)
    , target_(std::move(target))
    , cancellation_(cancellation)
    , targetPath_(analysis::canonicalPath(target_.declaringFile))
    , candidates_(documents, index, cancellation)
{
}

bool RenameScope::collect(const std::string& origin, std::vector<std::string>& uris, std::string& error) {
    if (target_.kind == Kind::Local) {
        uris = {origin};
        return isUnambiguous(*documents_.getDocument(origin), error);
    }
    candidates_.addFilesWith(target_.name);
    candidates_.addFile(target_.declaringFile);  // it may be outside of the workspace
    if (target_.kind == Kind::Member && !collectFamily(error)) return false;

    for (const auto& uri : candidates_.uris()) {
        cancellation_.throwIfCancelled();
        const Document& doc = *documents_.getDocument(uri);
        if (uri != origin && !isEdited(doc)) continue;
        // MYT-535 — occurrences come from the tokens, which stop at a lexer
        // error: the ones behind it would silently be left out.
        if (!doc.tokensCoverContent()) {
            error = "cannot rename '" + target_.name + "': " + UriUtils::uriToFilePath(uri) +
                    " has a syntax error that hides part of its text; fix it first";
            return false;
        }
        if (!isUnambiguous(doc, error)) return false;
        uris.push_back(uri);
    }
    return true;
}

// Whether `doc` uses the target. An open document with a declaration of its
// own counts as well: the user has both in view, so isUnambiguous asks.
bool RenameScope::isEdited(const Document& doc) const {
    if (!analysis::mentions(doc.content, target_.name)) return false;
    if (seesTarget(doc) || usesWithoutImport(doc)) return true;
    if (doc.diskSnapshot || target_.kind == Kind::ScriptVariable) return false;
    if (!doc.tokensCoverContent()) return true;
    return std::any_of(doc.symbolLocations.begin(), doc.symbolLocations.end(), [&](const auto& symbol) {
        return symbol.first == target_.name || !ownerIn(symbol.first, target_.name).empty();
    });
}

bool RenameScope::isTargetFile(const std::string& file) const {
    return file == target_.declaringFile || analysis::canonicalPath(file) == targetPath_;
}

bool RenameScope::seesTarget(const Document& doc) const {
    if (target_.kind == Kind::ScriptVariable) {
        return isTargetFile(doc.uri) || doc.importSummary.files.count(targetPath_) > 0;
    }
    if (target_.kind == Kind::TopLevel) {
        const auto it = doc.symbolLocations.find(target_.name);
        return it != doc.symbolLocations.end() && isTargetFile(it->second.uri);
    }
    return std::any_of(family_.begin(), family_.end(), [&](const auto& type) {
        const auto it = doc.symbolLocations.find(type.first + "." + target_.name);
        return it != doc.symbolLocations.end() && sameFile(it->second.uri, type.second);
    });
}

// A file can use what it does not import when a program imports both files.
// It then means the target if no other file declares that name.
bool RenameScope::usesWithoutImport(const Document& doc) const {
    if (target_.kind == Kind::ScriptVariable) return false;
    const TypeReferences types = TypeReferenceCollector::collect(doc.ast);
    const auto usesUnseen = [&](const std::string& type, const std::string& file) {
        return types.referenced.count(type) && !types.genericParams.count(type) && !doc.symbolLocations.count(type)
            && isDeclaredOnce(type, file);
    };
    if (target_.kind == Kind::Member) {
        return std::any_of(family_.begin(), family_.end(),
                           [&](const auto& type) { return usesUnseen(type.first, type.second); });
    }
    if (usesUnseen(target_.name, target_.declaringFile)) return true;
    return !doc.symbolLocations.count(target_.name)
        && callsFunction(doc, target_.name, callhier::CallResolver(documents_, {doc.uri}, graph_))
        && isDeclaredOnce(target_.name, target_.declaringFile);
}

bool RenameScope::isDeclaredOnce(const std::string& name, const std::string& file) const {
    const auto& uris = candidates_.uris();
    return std::none_of(uris.begin(), uris.end(), [&](const std::string& uri) {
        const auto& symbols = documents_.getDocument(uri)->symbolLocations;
        const auto it = symbols.find(name);
        return it != symbols.end() && !sameFile(it->second.uri, file);
    });
}

// From the declaring class to every type that declares the member and is
// above or below one that is in already, or shares a subtype with it.
bool RenameScope::collectFamily(std::string& error) {
    std::map<std::string, std::string> declaring;  // type → file; ordered, for the same answer each time
    for (const auto& uri : candidates_.uris()) {
        for (const auto& [key, info] : documents_.getDocument(uri)->symbolLocations) {
            const std::string owner = ownerIn(key, target_.name);
            if (!owner.empty() && owner != analysis::kObjectClassName) declaring.emplace(owner, info.uri);
        }
    }
    const callhier::CallResolver types(documents_, candidates_.uris(), graph_);
    const auto subtypesOf = [&](const std::string& type) {
        std::unordered_set<std::string> names;
        if (graph_) {
            for (const auto& subtype : graph_->transitiveSubtypes(type)) names.insert(subtype.name);
        }
        return names;
    };
    family_ = {{target_.declaringClass, target_.declaringFile}};
    std::vector<std::string> ahead{target_.declaringClass};
    while (!ahead.empty()) {
        const std::string current = std::move(ahead.back());
        ahead.pop_back();
        const auto below = subtypesOf(current);
        for (const auto& [type, file] : declaring) {
            if (family_.count(type)) continue;
            const auto others = subtypesOf(type);
            const bool related = types.isBelow(type, current) || types.isBelow(current, type)
                || std::any_of(others.begin(), others.end(), [&](const auto& name) { return below.count(name) > 0; });
            if (!related) continue;
            family_.emplace(type, file);
            ahead.push_back(type);
        }
    }
    for (const auto& [type, file] : family_) {
        if (!isUnderLib(file)) continue;
        error = "cannot rename '" + target_.name + "': it overrides or implements the built-in '" + type + "." +
                target_.name + "' (defined in lib/)";
        return false;
    }
    return true;
}

bool RenameScope::isUnambiguous(const Document& doc, std::string& error) const {
    const bool isVariable = target_.kind == Kind::Local || target_.kind == Kind::ScriptVariable;
    if (isVariable && !variableIsUnambiguous(doc, error)) return false;
    for (const auto& [key, info] : doc.symbolLocations) {
        // A local variable hides what the document imports.
        if (target_.kind == Kind::Local && info.uri != doc.uri) continue;
        if (key == target_.name) {
            if (target_.kind == Kind::TopLevel && isTargetFile(info.uri)) continue;
            error = ambiguous(target_, target_.kind == Kind::TopLevel
                ? "also declared as a top-level symbol in another file" : "also declared as a top-level symbol");
            return false;
        }
        const std::string owner = ownerIn(key, target_.name);
        if (owner.empty()) continue;
        if (target_.kind != Kind::Member) {
            error = ambiguous(target_, "also declared as a class member, in '" + owner + "'");
            return false;
        }
        // Every class extends Object: its method is overridden, not another one.
        if (owner == analysis::kObjectClassName) continue;
        const auto member = family_.find(owner);
        if (member != family_.end() && sameFile(info.uri, member->second)) continue;
        error = ambiguous(target_, "also declared in '" + owner + "'");
        return false;
    }
    return true;
}

// At most one declaration, and for a script variable none in another file than its own.
bool RenameScope::variableIsUnambiguous(const Document& doc, std::string& error) const {
    const int declarations = variableDeclarations(doc, target_.name);
    if (declarations > (target_.kind == Kind::Local || isTargetFile(doc.uri) ? 1 : 0)) {
        error = "cannot rename '" + target_.name + "': declared in multiple scopes in this file";
        return false;
    }
    return true;
}

} // namespace mtype::lsp
