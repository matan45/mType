#include "RenameConflicts.hpp"

#include "NameAtCursor.hpp"
#include "../DocumentManager.hpp"
#include "../analysis/DeclarationAtCursor.hpp"
#include "../analysis/NativeNames.hpp"
#include "../utils/UriUtils.hpp"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <utility>

namespace mtype::lsp {

using analysis::canonicalPath;
using analysis::TokenRange;
using analysis::TypeMemberKind;
using callhier::NameMeaning;
using Kind = RenameTarget::Kind;
using TT = token::TokenType;

namespace {

const std::string kBuilder = "Builder";

bool isCapital(const std::string& name) { return std::isupper(static_cast<unsigned char>(name.front())) != 0; }

TT typeAt(const Document& doc, std::size_t token) {
    return token < doc.tokens.size() ? doc.tokens[token].type : TT::END;
}

std::string placeOf(const Document& doc, std::size_t token) {
    return UriUtils::uriToFilePath(doc.uri) + ":" + std::to_string(doc.tokens[token].location.getLine());
}

std::string placeOf(const ProgramType& type, const Range& range) {
    return type.file + ":" + std::to_string(range.start.line + 1);
}

std::string placeOf(const ProgramType& type) { return placeOf(type, type.facts.decl.nameRange); }

std::string declaredAlready(const std::string& name, const std::string& place) {
    return "'" + name + "' is declared already in " + place;
}

// Whether the compiler refuses the two under one name: it counts the object as
// a first parameter of the later one, so `f()` behind `f(Dog other)` in `Dog`
// repeats it.
bool isRepeated(const ProgramType& type, const analysis::TypeMember& first, const analysis::TypeMember& later) {
    if (first.isStatic || later.isStatic || first.arity != later.arity + 1) return false;
    return first.paramTypes.front() == type.name() && first.nameRange.start.line <= later.nameRange.start.line;
}

// The same for `member` and the methods `name` of its type.
bool isRepeatedWith(const ProgramType& type, const analysis::TypeMember& member, const std::string& name) {
    const auto& members = type.facts.members;
    return std::any_of(members.begin(), members.end(), [&](const analysis::TypeMember& other) {
        const bool isMethod = other.kind == TypeMemberKind::Method && other.name == name;
        return isMethod && (isRepeated(type, member, other) || isRepeated(type, other, member));
    });
}

// Where the local that `meaning` declares is visible.
TokenRange scopeOf(const Document& doc, const NameMeaning& meaning) {
    if (meaning.use.isUntyped) return analysis::callableAround(doc.tokens, meaning.token);
    return analysis::scopeOfVariable(doc.tokens, meaning.token);
}

} // namespace

RenameConflicts::RenameConflicts(ProgramNames& names, const RenameScope& scope, std::string newName,
                                 const CancellationToken& cancellation)
    : names_(names), scope_(scope), target_(scope.target()), newName_(std::move(newName)), cancellation_(cancellation)
{
}

std::string RenameConflicts::find(const RenameScope::Tokens& edited) {
    const auto declaring = target_.kind == Kind::TopLevel ? names_.types().find(target_.name, target_.file)
                                                          : ProgramTypes::Types{};
    isType_ = !declaring.empty();
    std::string reason = ofSpelling();
    if (reason.empty()) {
        findFiles();
        reason = ofDeclarations();
    }
    for (const auto* doc : documents()) {
        if (!reason.empty()) break;
        cancellation_.throwIfCancelled();
        const auto found = edited.find(doc->uri);
        const auto edits = found != edited.end() ? found->second : std::vector<std::size_t>{};
        const bool hasName = analysis::mentions(doc->content, newName_);
        if (edits.empty() && (!hasName || target_.isOfOneDocument())) continue;
        const View view = viewOf(*doc, edits);
        reason = atEdits(view);
        if (reason.empty() && hasName) reason = atNewName(view);
    }
    if (reason.empty()) return "";
    const std::string generated = target_.isAccessor ? ", which is generated from the field," : "";
    return "cannot rename '" + target_.name + "'" + generated + " to '" + newName_ + "': " + reason;
}

bool RenameConflicts::isVariable() const {
    return target_.kind == Kind::Local || target_.kind == Kind::ScriptVariable || target_.kind == Kind::Field;
}

// Also an alias of one.
bool RenameConflicts::isFunction() const {
    return (target_.kind == Kind::TopLevel && !isType_) || (target_.kind == Kind::Alias && !isCapital(target_.name));
}

// ---- where to look ----

void RenameConflicts::findFiles() {
    auto& types = names_.types();
    for (const auto* type : scope_.family()) {
        for (const auto& member : type->facts.members) {
            const bool isMethod = member.kind == TypeMemberKind::Method;
            if (isMethod && member.name == target_.name) counts_.insert(member.arity);
        }
        const auto below = types.below(*type);
        below_.insert(below.begin(), below.end());
    }
    if (target_.kind == Kind::Method) {
        for (const auto* type : below_) files_.insert(type->file);
    } else if (!target_.isOfOneDocument()) {
        files_ = scope_.connected();
    } else if (target_.kind == Kind::Local && target_.use.isUntyped) {
        // `x = 1;` writes the script variable of any file that a program brings along.
        names_.loadAllWith(newName_);
        files_ = names_.imports().programsWith(target_.file);
    } else {
        files_ = names_.imports().importsOf(target_.file);
    }
    names_.loadAmong(files_, newName_);
}

std::vector<const Document*> RenameConflicts::documents() const {
    std::vector<const Document*> found;
    const auto all = names_.documents();
    std::copy_if(all.begin(), all.end(), std::back_inserter(found),
                 [this](const Document* doc) { return files_.count(canonicalPath(doc->uri)) > 0; });
    return found;
}

RenameConflicts::View RenameConflicts::viewOf(const Document& doc, const std::vector<std::size_t>& edits) const {
    View view{doc, canonicalPath(doc.uri), {}, regionsOf(doc, edits)};
    std::copy_if(edits.begin(), edits.end(), std::back_inserter(view.edits),
                 [&doc](std::size_t token) { return !isBehindReceiver(doc, token); });
    return view;
}

std::vector<TokenRange> RenameConflicts::regionsOf(const Document& doc, const std::vector<std::size_t>& edits) const {
    const auto& tokens = doc.tokens;
    if (edits.empty()) return {};
    std::vector<TokenRange> regions;
    if (target_.kind == Kind::TypeParameter) {
        regions.push_back({target_.scope, analysis::declarationEnd(tokens, target_.scope)});
    } else if (target_.kind == Kind::Local) {
        // The first place is the declaration.
        regions.push_back(target_.use.isUntyped ? analysis::callableAround(tokens, edits.front())
                                                : analysis::scopeOfVariable(tokens, edits.front()));
        const bool hasAll = std::all_of(edits.begin(), edits.end(),
                                        [&regions](std::size_t token) { return regions.front().holds(token); });
        if (!hasAll) regions.front() = {0, tokens.size()};
    } else if (target_.kind == Kind::Field) {
        for (const std::size_t token : edits) {
            if (analysis::isConstructorParameter(tokens, token)) regions.push_back(analysis::scopeOfVariable(tokens, token));
        }
    }
    return regions;
}

// ---- the name, and what is declared with it ----

std::string RenameConflicts::ofSpelling() const {
    if (analysis::isLanguageType(newName_)) return "'" + newName_ + "' is a type of the language";
    const bool isMethod = target_.kind == Kind::Method;
    if ((isFunction() || isMethod) && isCapital(newName_)) {
        return "the name of a function or method must start with a lowercase letter";
    }
    if (isFunction() && analysis::isNativeFunction(newName_)) return "'" + newName_ + "' is a function of the language";
    const bool isTypeName = isType_ || target_.kind == Kind::TypeParameter || target_.kind == Kind::Alias;
    return isTypeName && !isFunction() && !isCapital(newName_) ? "the name of a type must start with a capital letter" : "";
}

std::string RenameConflicts::ofDeclarations() {
    if (target_.isMember()) return ofMembers();
    if (target_.kind == Kind::Local || target_.kind == Kind::ScriptVariable) return ofScriptVariables();
    std::string reason = ofTypes(newName_);
    if (reason.empty() && isType_) reason = ofGeneratedTypes();
    if (reason.empty() && isFunction()) reason = ofFunctions();
    if (reason.empty() && target_.kind == Kind::Alias) reason = ofScriptVariables();
    return reason;
}

// A field or method of that name in a type that has the renamed member, or
// above one: it would clash, or override or be overridden.
std::string RenameConflicts::ofMembers() {
    const bool isMethod = target_.kind == Kind::Method;
    if (isMethod && analysis::isObjectMethod(newName_)) return "every object has a method of that name";
    auto& types = names_.types();
    std::unordered_set<const ProgramType*> around;
    for (const auto* type : inOrder(below_)) {
        cancellation_.throwIfCancelled();
        if (!types.knowsAllAbove(*type)) return "it is not known what '" + type->name() + "' inherits, in " + placeOf(*type);
        const auto above = types.above(*type);
        around.insert(above.begin(), above.end());
    }
    for (const auto* type : inOrder(around)) {
        if (isMethod && analysis::isScriptHook(newName_) && type->hasAnnotation("Script")) {
            return "the engine would call it on the @Script class '" + type->name() + "' in " + placeOf(*type);
        }
        for (const auto& member : type->facts.members) {
            if (member.name != newName_ || (member.kind == TypeMemberKind::Method) != isMethod) continue;
            // The number of the arguments tells which overload is called; their types may not.
            const bool isOverload = isMethod && !counts_.count(member.arity);
            if (isOverload && !isRepeatedWith(*type, member, target_.name)) continue;
            const std::string how = isOverload ? ", and the compiler takes the two for one" : ", with as many parameters";
            return declaredAlready(type->name() + "." + newName_, placeOf(*type, member.nameRange)) + (isMethod ? how : "");
        }
    }
    return "";
}

std::string RenameConflicts::ofTypes(const std::string& name) {
    const auto named = names_.types().named(name, files_);
    if (named.empty()) return "";
    return declaredAlready(name, placeOf(*inOrder({named.begin(), named.end()}).front()));
}

// @Builder generates `DogBuilder` from `Dog`.
std::string RenameConflicts::ofGeneratedTypes() {
    for (const auto* type : names_.types().find(target_.name, target_.file)) {
        if (type->hasAnnotation(kBuilder)) return ofTypes(newName_ + kBuilder);
    }
    const std::size_t end = newName_.size() > kBuilder.size() ? newName_.size() - kBuilder.size() : 0;
    if (end == 0 || newName_.compare(end, std::string::npos, kBuilder) != 0) return "";
    for (const auto* type : names_.types().named(newName_.substr(0, end), files_)) {
        if (type->hasAnnotation(kBuilder)) return "@Builder generates it from '" + type->name() + "' in " + placeOf(*type);
    }
    return "";
}

std::string RenameConflicts::ofFunctions() {
    const auto all = documents();
    for (const auto* doc : all) {
        if (target_.kind != Kind::TopLevel || canonicalPath(doc->uri) != target_.file) continue;
        for (const auto* function : callhier::collectFunctionsByName(doc, target_.name)) {
            counts_.insert(function->getParameterCount());
        }
    }
    for (const auto* doc : all) {
        for (const auto* function : callhier::collectFunctionsByName(doc, newName_)) {
            isDeclared_ = true;
            const bool isOverload = target_.kind == Kind::TopLevel && !counts_.count(function->getParameterCount());
            if (isOverload) continue;
            return declaredAlready(newName_, UriUtils::uriToFilePath(doc->uri) + ":" +
                                                 std::to_string(function->getLocation().getLine()));
        }
    }
    return "";
}

std::string RenameConflicts::ofScriptVariables() {
    for (const auto* doc : documents()) {
        if (!callhier::declaresScriptVariable(*doc, newName_)) continue;
        for (const auto& meaning : callhier::meaningsOf(*doc, newName_)) {
            const bool declares = meaning.kind == NameMeaning::Kind::ScriptVariable && meaning.use.isDeclaration;
            if (declares) return declaredAlready(newName_, placeOf(*doc, meaning.token));
        }
    }
    return "";
}

// ---- the places that are edited ----

std::string RenameConflicts::atEdits(const View& view) {
    std::unordered_set<std::string> seen;
    for (const std::size_t token : view.edits) {
        const TT next = typeAt(view.doc, token + 1);
        const bool startsType = isCapital(newName_) && !isCapital(target_.name) && (next == TT::LBRACKET || next == TT::LESS);
        if (isVariable() && startsType) {
            return "a name with a capital letter reads as that of a type in " + placeOf(view.doc, token);
        }
        const std::string type = analysis::enclosingTypeName(view.doc.tokens, *view.doc.tokenOffsets, token);
        if (type.empty() || !seen.insert(type).second) continue;
        if (std::string reason = ofMembersAround(view, type); !reason.empty()) return reason;
    }
    if (target_.kind != Kind::Field) return "";
    // Where the field is used by its bare name it would hide the variable.
    const auto* owner = *scope_.family().begin();
    const Position declared = owner->member(target_.name, TypeMemberKind::Field)->nameRange.start;
    const bool isUsed = std::any_of(view.edits.begin(), view.edits.end(), [&](std::size_t token) {
        const auto& at = view.doc.tokens[token].location;
        return view.file != owner->file || at.getLine() - 1 != declared.line || at.getColumn() - 1 != declared.character;
    });
    return isUsed ? ofScriptVariables() : "";
}

// In a class a bare name means its member first: a field before a script
// variable, a method before a function.
std::string RenameConflicts::ofMembersAround(const View& view, const std::string& type) {
    const bool isOfVariable = target_.kind == Kind::Local || target_.kind == Kind::ScriptVariable;
    if (!isOfVariable && !isFunction()) return "";
    const auto kind = isOfVariable ? TypeMemberKind::Field : TypeMemberKind::Method;
    for (const auto* start : names_.types().find(type, view.file)) {
        for (const auto* above : names_.types().above(*start)) {
            for (const auto& member : above->facts.members) {
                if (member.name != newName_ || member.kind != kind) continue;
                if (!isOfVariable && !counts_.empty() && !counts_.count(member.arity)) continue;
                return declaredAlready(above->name() + "." + newName_, placeOf(*above, member.nameRange));
            }
        }
    }
    return "";
}

// ---- the places that have the new name ----

std::string RenameConflicts::atNewName(const View& view) {
    if (!view.doc.lastParseSucceeded || !view.doc.tokensCoverContent()) {
        return UriUtils::uriToFilePath(view.doc.uri) + " has a syntax error that hides what '" + newName_ +
               "' means there; fix it first";
    }
    for (const auto& meaning : callhier::meaningsOf(view.doc, newName_)) {
        if (!isInTheWay(view, meaning)) continue;
        return "'" + newName_ + "' stands for something else already in " + placeOf(view.doc, meaning.token);
    }
    return "";
}

bool RenameConflicts::isInTheWay(const View& view, const NameMeaning& meaning) const {
    if (isBehindReceiver(view.doc, meaning.token)) return false;
    const bool isCall = isCallable(view.doc, meaning);
    if (target_.kind == Kind::Alias) return true;
    if (target_.kind == Kind::Method) {
        return isCall && meaning.kind != NameMeaning::Kind::Method && isInFamily(view, meaning.token);
    }
    if (isType_) return !isCall && isInTheWayOfType(view, meaning);
    // A function that is called and that no file declares is one of the host.
    if (isFunction()) {
        return meaning.kind == NameMeaning::Kind::Alias
            || (isCall && meaning.kind != NameMeaning::Kind::Method && !isDeclared_);
    }
    return !isCall && isInTheWayOfVariable(view, meaning);
}

bool RenameConflicts::isInTheWayOfVariable(const View& view, const NameMeaning& meaning) const {
    const bool isVisible = std::any_of(view.regions.begin(), view.regions.end(),
                                       [&](const TokenRange& region) { return region.holds(meaning.token); });
    if (isVisible || hidesAnEdit(view, meaning)) return true;
    if (target_.kind == Kind::ScriptVariable) return isInTheWayOfScriptVariable(view, meaning);
    if (target_.kind == Kind::Field) return isInTheWayOfField(view, meaning);
    return meaning.kind == NameMeaning::Kind::ScriptVariable;
}

bool RenameConflicts::isInTheWayOfScriptVariable(const View& view, const NameMeaning& meaning) const {
    switch (meaning.kind) {
        // Without a type it would write the script variable from now on.
        case NameMeaning::Kind::Local: return meaning.use.isUntyped;
        case NameMeaning::Kind::Field:
        case NameMeaning::Kind::Method:
        case NameMeaning::Kind::BuiltIn:
        case NameMeaning::Kind::Annotation: return false;
        case NameMeaning::Kind::ScriptVariable:
        case NameMeaning::Kind::Imported:
        case NameMeaning::Kind::Unknown: return true;
        default: return !view.edits.empty();
    }
}

bool RenameConflicts::isInTheWayOfField(const View& view, const NameMeaning& meaning) const {
    if (!isInFamily(view, meaning.token)) return false;
    // A parameter of the constructor fills the field of its name.
    if (meaning.kind == NameMeaning::Kind::Local) {
        return meaning.use.isUntyped || analysis::isConstructorParameter(view.doc.tokens, meaning.token);
    }
    return meaning.kind != NameMeaning::Kind::Field && meaning.kind != NameMeaning::Kind::Annotation;
}

bool RenameConflicts::isInTheWayOfType(const View& view, const NameMeaning& meaning) const {
    switch (meaning.kind) {
        case NameMeaning::Kind::TopLevel:
        case NameMeaning::Kind::Listed:
        case NameMeaning::Kind::Alias:
        case NameMeaning::Kind::Annotation: return true;
        default: return !view.edits.empty();
    }
}

// ---- helpers ----

// Functions and methods have names apart from those of variables.
bool RenameConflicts::isCallable(const Document& doc, const NameMeaning& meaning) const {
    if (meaning.kind == NameMeaning::Kind::Method) return true;
    if (meaning.kind == NameMeaning::Kind::TopLevel && !isCapital(newName_)) return true;
    const bool isNew = meaning.token > 0 && doc.tokens[meaning.token - 1].type == TT::NEW;
    return typeAt(doc, meaning.token + 1) == TT::LPAREN && !isNew;
}

// Whether the class around a place has the renamed member.
bool RenameConflicts::isInFamily(const View& view, std::size_t token) const {
    const std::string type = analysis::enclosingTypeName(view.doc.tokens, *view.doc.tokenOffsets, token);
    return std::any_of(below_.begin(), below_.end(), [&](const ProgramType* member) {
        return member->name() == type && member->file == view.file;
    });
}

// Whether a place declares the new name for a part of the text where the
// renamed one is used.
bool RenameConflicts::hidesAnEdit(const View& view, const NameMeaning& meaning) const {
    TokenRange scope;
    if (meaning.kind == NameMeaning::Kind::Local && meaning.use.isDeclaration) {
        scope = scopeOf(view.doc, meaning);
    } else if (meaning.kind == NameMeaning::Kind::TypeParameter && meaning.token == meaning.scope) {
        scope = {meaning.token, analysis::declarationEnd(view.doc.tokens, meaning.token)};
    } else {
        return false;
    }
    return std::any_of(view.edits.begin(), view.edits.end(), [&scope](std::size_t token) { return scope.holds(token); });
}

} // namespace mtype::lsp
