#include "RenameScope.hpp"

#include "NameAtCursor.hpp"
#include "../DocumentManager.hpp"
#include "../analysis/ImplicitObjectClass.hpp"
#include "../analysis/NativeNames.hpp"
#include "../analysis/TypeHierarchy.hpp"
#include "../utils/LSPUtils.hpp"
#include "../utils/UriUtils.hpp"
#include "../../../mType/environment/EnvironmentBuilder.hpp"
#include "../../../mType/optimizer/passes/shared/AccessorNaming.hpp"

#include <algorithm>
#include <tuple>
#include <utility>

namespace mtype::lsp {

using analysis::canonicalPath;
using analysis::TypeMemberKind;
using callhier::NameMeaning;
using Kind = RenameTarget::Kind;
using TT = token::TokenType;

namespace {

// What the engine calls by name on an object of a @Script class.
const std::unordered_set<std::string> kScriptHooks = {
    "onStart", "onUpdate", "onDestroy", "onLateUpdate", "onFixedUpdate", "onEnable", "onDisable"
};

bool isObjectMethod(const std::string& name) {
    static const auto environment = environment::EnvironmentBuilder::createDefault();
    const analysis::TypeHierarchy hierarchy(*environment);
    return !hierarchy.methodsNamed(analysis::kObjectClassName, name, analysis::MemberScope::Instance).empty();
}

TT typeAt(const Document& doc, std::size_t token) {
    return token < doc.tokens.size() ? doc.tokens[token].type : TT::END;
}

bool isBehindReceiver(const Document& doc, std::size_t token) {
    const TT before = token > 0 ? doc.tokens[token - 1].type : TT::END;
    return before == TT::DOT || before == TT::QUESTION_DOT || before == TT::SCOPE;
}

bool isCall(const Document& doc, std::size_t token) { return typeAt(doc, token + 1) == TT::LPAREN; }

// For the same answer each time.
std::vector<const ProgramType*> sorted(const std::unordered_set<const ProgramType*>& types) {
    std::vector<const ProgramType*> all(types.begin(), types.end());
    std::sort(all.begin(), all.end(), [](const ProgramType* a, const ProgramType* b) {
        return std::tie(a->name(), a->file) < std::tie(b->name(), b->file);
    });
    return all;
}

bool hasName(const Document& doc, const std::string& name) {
    return std::any_of(doc.tokens.begin(), doc.tokens.end(),
                       [&](const token::Token& tok) { return utils::isNamed(doc, tok, name); });
}

} // namespace

bool isOfStandardLibrary(const std::string& file) {
    std::string normalized = file;
    std::replace(normalized.begin(), normalized.end(), '\\', '/');
    return normalized.find("/lib/") != std::string::npos
        || normalized.find("/mt_modules/@mTypeLib/") != std::string::npos;
}

RenameScope::RenameScope(ProgramNames& names, RenameTarget target, const CancellationToken& cancellation)
    : names_(names), target_(std::move(target)), cancellation_(cancellation)
{
    if (!target_.isOfOneDocument()) names_.loadAllWith(target_.name);
}

std::string RenameScope::refusal(const std::string& reason) const {
    return "cannot rename '" + target_.name + "': " + reason;
}

bool RenameScope::collect(Tokens& tokens, std::string& error) {
    if (!isRenameable(error) || !isDeclaredOnce(error)) return false;
    connect();
    if (!usesBuilder(error)) return false;
    for (const auto* doc : names_.documents()) {
        cancellation_.throwIfCancelled();
        if (!connected_.count(canonicalPath(doc->uri)) || !analysis::mentions(doc->content, target_.name)) continue;
        std::vector<std::size_t> found;
        if (!collectIn(*doc, found, error)) return false;
        if (!found.empty()) tokens.emplace(doc->uri, std::move(found));
    }
    return true;
}

// ---- what is renamed ----

bool RenameScope::isRenameable(std::string& error) {
    if (isOfStandardLibrary(target_.file)) {
        error = refusal("it is declared in the standard library");
        return false;
    }
    if (!target_.isMember()) return true;
    for (const auto* type : names_.types().find(target_.type, target_.file)) {
        if (type->file == target_.file) owner_ = type;
    }
    const auto kind = target_.kind == Kind::Method ? TypeMemberKind::Method : TypeMemberKind::Field;
    const auto* member = owner_ ? owner_->member(target_.name, kind) : nullptr;
    if (!member) {
        error = refusal("its declaration was not found");
        return false;
    }
    family_ = {owner_};
    if (target_.kind == Kind::Field) return true;
    if (isObjectMethod(target_.name)) {
        error = refusal("every object has a method of that name");
        return false;
    }
    // A static method is hidden, not overridden.
    return owner_->isStatic(target_.name) || hasRenameableFamily(error);
}

bool RenameScope::hasRenameableFamily(std::string& error) {
    for (const auto* type : names_.types().sharing(*owner_, target_.name)) family_.insert(type);
    for (const auto* type : sorted(family_)) {
        cancellation_.throwIfCancelled();
        const std::string reason = reasonAgainst(*type);
        if (reason.empty()) continue;
        error = refusal(reason);
        return false;
    }
    return true;
}

// Why the method of `type` must keep its name; "" when it need not.
std::string RenameScope::reasonAgainst(const ProgramType& type) const {
    const std::string method = "'" + type.name() + "." + target_.name + "'";
    if (isOfStandardLibrary(type.file)) return "it overrides or implements " + method + " of the standard library";
    if (target_.isAccessor && &type != owner_) return "it is generated, and overrides or is overridden by " + method;
    if (!target_.isAccessor && type.member(target_.name, TypeMemberKind::Method)->isSynthetic) {
        return method + " is generated from a field; rename the field";
    }
    if (!kScriptHooks.count(target_.name)) return "";
    const auto below = names_.types().below(type);
    const bool isScript = std::any_of(below.begin(), below.end(),
                                      [](const ProgramType* sub) { return sub->hasAnnotation("Script"); });
    return isScript ? "the engine calls " + method + " of a @Script class by this name" : "";
}

// Two declarations that say the same no longer do when only one is renamed.
bool RenameScope::isDeclaredOnce(std::string& error) {
    auto meant = family_;
    if (target_.kind == Kind::TopLevel) {
        const auto types = names_.types().find(target_.name, target_.file);
        meant.insert(types.begin(), types.end());
    }
    for (const auto* type : sorted(meant)) {
        const auto* twin = names_.types().twinOf(*type);
        if (!twin) continue;
        error = refusal("'" + type->name() + "' is declared twice in a program, in " + type->file + " and " + twin->file);
        return false;
    }
    return true;
}

std::vector<RenameTarget> RenameScope::accessors() const {
    namespace shared = optimizer::passes::shared;
    std::vector<RenameTarget> found;
    if (target_.kind != Kind::Field || !owner_) return found;
    for (const auto& name : {shared::getterName(target_.name), shared::setterName(target_.name)}) {
        const auto* method = owner_->member(name, TypeMemberKind::Method);
        if (!method || !method->isSynthetic) continue;
        RenameTarget accessor = target_;
        accessor.name = name;
        accessor.kind = Kind::Method;
        accessor.isAccessor = true;
        found.push_back(std::move(accessor));
    }
    return found;
}

// ---- where it can be used ----

void RenameScope::connect() {
    connected_ = {target_.file};
    if (target_.isOfOneDocument()) return;
    ProgramNames::Files declaring{target_.file};
    for (const auto* type : family_) declaring.push_back(type->file);
    connected_ = names_.connectedWith(declaring, target_.name);
}

// `Dog` and its `DogBuilder`, which @Builder generates, are renamed together
// by the compiler: a file that names the latter would no longer find it.
bool RenameScope::usesBuilder(std::string& error) {
    if (target_.kind != Kind::TopLevel) return true;
    const auto types = names_.types().find(target_.name, target_.file);
    if (types.empty() || !types.front()->hasAnnotation("Builder")) return true;
    const std::string builder = target_.name + "Builder";
    names_.loadAllWith(builder);
    for (const auto* doc : names_.documents()) {
        if (!connected_.count(canonicalPath(doc->uri)) || !hasName(*doc, builder)) continue;
        error = refusal("'" + builder + "', which @Builder generates from it, is used in " +
                        UriUtils::uriToFilePath(doc->uri));
        return false;
    }
    return true;
}

bool RenameScope::collectIn(const Document& doc, std::vector<std::size_t>& tokens, std::string& error) {
    const std::string path = UriUtils::uriToFilePath(doc.uri);
    // MYT-535 — occurrences come from the tokens, which stop at a lexer error,
    // and what they mean from the AST, which is that of an earlier text then.
    if (!doc.lastParseSucceeded || !doc.tokensCoverContent()) {
        error = refusal(path + " has a syntax error that hides what the name means there; fix it first");
        return false;
    }
    const std::string file = canonicalPath(doc.uri);
    const bool importsVariable = target_.kind == Kind::ScriptVariable && file != target_.file
        && names_.imports().importsOf(file).count(target_.file) > 0;
    for (const auto& meaning : callhier::meaningsOf(doc, target_.name, importsVariable)) {
        reason_.clear();
        Answer means = answer(doc, meaning);
        if (means == Answer::Unknown) means = answerInPrograms(doc, meaning);
        if (means == Answer::Yes) tokens.push_back(meaning.token);
        if (means != Answer::Unknown) continue;
        const std::string place = path + ":" + std::to_string(doc.tokens[meaning.token].location.getLine());
        error = refusal((reason_.empty() ? "it is not known whether it is meant" : reason_) + " in " + place);
        return false;
    }
    return true;
}

// ---- what a place means ----

RenameScope::Answer RenameScope::answer(const Document& doc, const NameMeaning& meaning) {
    const std::string file = canonicalPath(doc.uri);
    const bool isVariable = target_.kind == Kind::ScriptVariable;
    const bool isTopLevel = target_.kind == Kind::TopLevel;
    switch (meaning.kind) {
        case NameMeaning::Kind::Local: return answerOfLocal(doc, meaning);
        case NameMeaning::Kind::ScriptVariable: return isVariable && file == target_.file ? Answer::Yes : Answer::No;
        case NameMeaning::Kind::Imported:
            return isVariable ? answerOfFiles(names_.variableFiles(target_.name, file)) : Answer::No;
        case NameMeaning::Kind::Field:
        case NameMeaning::Kind::Method:
            if (!target_.isMember()) return Answer::No;
            return answerOfMember({meaning.type, file, doc, meaning.kind == NameMeaning::Kind::Method});
        case NameMeaning::Kind::TopLevel:
            return isTopLevel ? answerOfFiles(names_.topLevelFiles(target_.name, file)) : Answer::No;
        case NameMeaning::Kind::Listed:
            if (isVariable) return answerOfFiles(names_.variableFiles(target_.name, file));
            return isTopLevel ? answerOfFiles(names_.topLevelFiles(target_.name, file)) : Answer::No;
        case NameMeaning::Kind::Alias: return target_.kind == Kind::Alias ? Answer::Yes : Answer::No;
        case NameMeaning::Kind::TypeParameter:
            return target_.kind == Kind::TypeParameter && meaning.scope == target_.scope ? Answer::Yes : Answer::No;
        case NameMeaning::Kind::Annotation:
        case NameMeaning::Kind::BuiltIn: return Answer::No;
        case NameMeaning::Kind::Unknown: break;
    }
    if (target_.isOfOneDocument()) return Answer::No;  // its scope knows all its uses
    return !target_.isMember() && isBehindReceiver(doc, meaning.token) ? Answer::No : Answer::Unknown;
}

RenameScope::Answer RenameScope::answerOfFiles(const ProgramNames::Files& files) {
    if (std::find(files.begin(), files.end(), target_.file) == files.end()) return Answer::No;
    if (files.size() == 1) return Answer::Yes;
    const auto other = std::find_if(files.begin(), files.end(),
                                    [this](const std::string& file) { return file != target_.file; });
    reason_ = "it is also declared in " + *other + ", which may be meant";
    return Answer::Unknown;
}

RenameScope::Answer RenameScope::answerOfLocal(const Document& doc, const NameMeaning& meaning) const {
    if (target_.kind == Kind::Local) return meansTheSame(meaning.use, target_.use) ? Answer::Yes : Answer::No;
    if (target_.kind == Kind::Field) {
        // A parameter that fills the field goes with it.
        const bool isFilling = canonicalPath(doc.uri) == target_.file
            && callhier::classFilledByName(doc, meaning.use, target_.name) == target_.type;
        return isFilling ? Answer::Yes : Answer::No;
    }
    // `x = 1;` in a function declares a variable, or writes the one that the
    // program declares if that comes first: the order of the imports decides.
    const bool mayWrite = target_.kind == Kind::ScriptVariable && meaning.use.isUntyped;
    return mayWrite ? Answer::Unknown : Answer::No;
}

RenameScope::Answer RenameScope::answerOfMember(const Receiver& receiver) {
    auto& types = names_.types();
    const auto kind = receiver.isCall ? TypeMemberKind::Method : TypeMemberKind::Field;
    const bool isSameKind = receiver.isCall == (target_.kind == Kind::Method);
    const auto found = types.find(receiver.type, receiver.file);
    if (found.empty()) {
        if (analysis::isNativeType(receiver.type)) return Answer::No;
        // No file declares `DogBuilder`: it has a method for each field of Dog.
        const auto& environment = receiver.doc.environment;
        const bool isGenerated = environment && analysis::TypeHierarchy(*environment).isKnownType(receiver.type);
        return isGenerated && isSameKind ? Answer::No : Answer::Unknown;
    }
    if (!isSameKind) return Answer::No;
    bool isMeant = false;
    bool isOther = false;
    for (const auto* type : found) {
        const auto declaring = types.declaring(*type, target_.name, kind);
        if (declaring.empty() && !types.knowsAllAbove(*type)) return Answer::Unknown;
        isOther = isOther || declaring.empty();
        for (const auto* owner : declaring) (family_.count(owner) ? isMeant : isOther) = true;
    }
    if (isMeant && isOther) {
        reason_ = "'" + receiver.type + "' is declared more than once, and may be another one";
        return Answer::Unknown;
    }
    return isMeant ? Answer::Yes : Answer::No;
}

RenameScope::Answer RenameScope::answerInPrograms(const Document& doc, const NameMeaning& meaning) {
    if (seenDocument_ != &doc) {
        seenDocument_ = &doc;
        seenByPrograms_.clear();
        for (const auto& environment : names_.environmentsOf(doc)) {
            seenByPrograms_.push_back(callhier::meaningsOf(doc, target_.name, false, environment));
        }
    }
    Answer all = Answer::Unknown;
    for (const auto& seen : seenByPrograms_) {
        const auto same = std::find_if(seen.begin(), seen.end(),
                                       [&](const NameMeaning& other) { return other.token == meaning.token; });
        const Answer one = same != seen.end() ? answer(doc, *same) : Answer::Unknown;
        if (one == Answer::Unknown || (all != Answer::Unknown && one != all)) return answerByName(doc, meaning.token);
        all = one;
    }
    return all != Answer::Unknown ? all : answerByName(doc, meaning.token);
}

// For a receiver whose type nothing tells: whether the programs have members
// of that name, and whether all of them are the target.
RenameScope::Answer RenameScope::answerByName(const Document& doc, std::size_t token) {
    if (!target_.isMember() || !isBehindReceiver(doc, token)) return Answer::Unknown;
    const bool call = isCall(doc, token);
    if (call != (target_.kind == Kind::Method)) {
        // `Dog::builder().name("Rex")`: a field gives its builder a method.
        const auto below = names_.types().below(*owner_);
        const bool hasBuilder = call && std::any_of(below.begin(), below.end(),
            [](const ProgramType* type) { return type->hasAnnotation("Builder"); });
        if (hasBuilder) reason_ = "the method that @Builder generates from the field may be meant";
        return hasBuilder ? Answer::Unknown : Answer::No;
    }
    const auto kind = call ? TypeMemberKind::Method : TypeMemberKind::Field;
    const auto declaring = names_.types().withMember(canonicalPath(doc.uri), target_.name, kind);
    const auto meant = std::count_if(declaring.begin(), declaring.end(),
                                     [this](const ProgramType* type) { return family_.count(type) > 0; });
    if (meant == 0) return Answer::No;
    const bool mayBeArray = !call && target_.name == "length";
    const bool isOnly = static_cast<std::size_t>(meant) == declaring.size() && !mayBeArray;
    if (!isOnly) reason_ = "the type of the object is not known, and other types have a member of that name";
    return isOnly ? Answer::Yes : Answer::Unknown;
}

} // namespace mtype::lsp
