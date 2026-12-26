#include "NameMeanings.hpp"

#include "CallSites.hpp"
#include "internal/ImportAliases.hpp"
#include "../analysis/DeclarationAtCursor.hpp"
#include "../analysis/EnclosingTypes.hpp"
#include "../analysis/ReceiverTypeResolver.hpp"
#include "../analysis/ScopeResolver.hpp"
#include "../analysis/TokenScopes.hpp"
#include "../analysis/TypeHierarchy.hpp"
#include "../analysis/TypeParameterScopes.hpp"
#include "../imports/ImportStatements.hpp"
#include "../utils/LSPUtils.hpp"
#include "../../../mType/environment/registry/ClassDefinition.hpp"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <unordered_set>
#include <utility>

namespace mtype::lsp::callhier {

namespace {

using analysis::kNoToken;
using analysis::TypeHierarchy;
using TT = token::TokenType;
using Kind = NameMeaning::Kind;

// What takes a look at the whole document is read once, not for each place.
class Reader {
public:
    // For a document with `tokenOffsets`.
    Reader(const Document& doc, const std::string& name, bool isImported,
           const std::shared_ptr<environment::Environment>& environment)
        : doc_(doc), name_(name), isImported_(isImported), environment_(environment), scopes_(environment)
        , imports_(imports::scanImports(doc.tokens, doc.content)), aliases_(imports_)
        , types_(doc.tokens, *doc.tokenOffsets), brackets_(doc.tokens)
        , typeParameters_(doc.tokens, brackets_, [this](std::size_t token) { return isName(token); }) {}

    std::vector<NameMeaning> read() {
        variables();
        forEachCall(doc_, [this](const AstPath& path) {
            // The name first: finding its token and its type takes the time.
            if (calledName(path) == name_) call(path);
        });
        for (std::size_t i = 0; i < doc_.tokens.size(); ++i) {
            if (isName(i) && !seen_.count(i)) add(i, other(i));
        }
        std::sort(meanings_.begin(), meanings_.end(),
                  [](const NameMeaning& a, const NameMeaning& b) { return a.token < b.token; });
        return std::move(meanings_);
    }

private:
    // ---- tokens ----

    TT typeAt(std::size_t index) const { return index < doc_.tokens.size() ? doc_.tokens[index].type : TT::END; }
    TT typeBefore(std::size_t index, std::size_t distance = 1) const {
        return index >= distance ? doc_.tokens[index - distance].type : TT::END;
    }
    bool isName(std::size_t index) const {
        return index < doc_.tokens.size() && utils::isNamed(doc_, doc_.tokens[index], name_);
    }

    void add(std::size_t token, NameMeaning meaning) {
        if (!isName(token) || !seen_.insert(token).second) return;
        meaning.token = token;
        meanings_.push_back(std::move(meaning));
    }

    static NameMeaning of(Kind kind) {
        NameMeaning meaning;
        meaning.kind = kind;
        return meaning;
    }

    // A member of `type`, which may be written as an import calls it.
    NameMeaning member(Kind kind, const std::string& type) const {
        if (type.empty()) return of(Kind::Unknown);
        if (isBuiltIn(type)) return of(Kind::BuiltIn);
        NameMeaning meaning = of(kind);
        meaning.type = aliases_.declaredName(TypeHierarchy::baseName(type));
        return meaning;
    }

    // ---- variables and fields ----

    void variables() {
        for (const auto& use : usesOf(doc_, name_, isImported_, environment_)) {
            switch (use.kind) {
                case NameUse::Kind::Variable: {
                    NameMeaning meaning = of(use.isScriptVariable ? Kind::ScriptVariable : Kind::Local);
                    meaning.use = use;
                    add(use.token, std::move(meaning));
                    break;
                }
                case NameUse::Kind::Field: add(use.token, member(Kind::Field, use.owner)); break;
                case NameUse::Kind::BuiltIn: add(use.token, of(Kind::BuiltIn)); break;
                case NameUse::Kind::Unbound:
                    // `Name::member`, and what an import lists, come last.
                    if (typeAt(use.token + 1) == TT::SCOPE || importAround(use.token)) break;
                    add(use.token, notInherited(types_.at(use.token), Kind::Imported));
                    break;
            }
        }
    }

    // A bare name that is no known member of the class around it.
    NameMeaning notInherited(const std::string& type, Kind kind) const {
        if (mayInherit(type)) return of(Kind::Unknown);
        return of(isAlias() ? Kind::Alias : kind);
    }

    // Whether `type` has a supertype that the environment does not know, so a
    // bare name inside may be one of its members.
    bool mayInherit(std::string type) const {
        if (type.empty()) return false;
        if (!environment_) return true;
        const TypeHierarchy hierarchy(*environment_);
        for (int depth = 0; depth < TypeHierarchy::kMaxDepth && !type.empty(); ++depth) {
            const auto cls = hierarchy.findClass(type);
            if (!cls) return !hierarchy.findInterface(type);
            const auto& interfaces = cls->getImplementedInterfaces();
            const bool knowsAll = std::all_of(interfaces.begin(), interfaces.end(),
                                              [&](const std::string& name) { return hierarchy.isKnownType(name); });
            if (!knowsAll) return true;
            type = hierarchy.parentOf(type);
        }
        return false;
    }

    // ---- calls ----

    void call(const AstPath& path) {
        const auto token = callNameToken(doc_, *path.back());
        if (!token || seen_.count(*token)) return;
        const auto* node = path.back();
        if (const auto* function = dynamic_cast<const nf::FunctionCallNode*>(node)) {
            add(*token, functionCall(path, *function));
        } else if (const auto* method = dynamic_cast<const nc::MethodCallNode*>(node)) {
            add(*token, methodCall(path, *method));
        } else if (dynamic_cast<const nc::SuperMethodCallNode*>(node)) {
            const auto* cls = callhier::enclosingType(path).cls;
            const bool isKnown = cls && environment_;
            add(*token, member(Kind::Method,
                               isKnown ? TypeHierarchy(*environment_).superTypeOf(cls->getClassName()) : ""));
        }
    }

    NameMeaning functionCall(const AstPath& path, const nf::FunctionCallNode& call) {
        // `Class::method(...)` without type arguments is a FunctionCallNode too.
        const std::string& written = call.getFunctionName();
        if (const std::size_t scope = written.rfind("::"); scope != std::string::npos) {
            return member(Kind::Method, written.substr(0, scope));
        }
        const TypeNode type = callhier::enclosingType(path);
        if (!type) return notInherited("", Kind::TopLevel);
        const ReceiverTypeResolver resolver(environment_, &doc_.ast, 0, 0, &scopes_.at(path));
        for (const auto& hit : resolver.bareMethodHits(name_)) {
            if (hit.params.size() == call.getArgumentCount()) return member(Kind::Method, hit.owner);
        }
        return notInherited(type.name(), Kind::TopLevel);
    }

    NameMeaning methodCall(const AstPath& path, const nc::MethodCallNode& call) {
        if (call.getIsStaticCall()) {
            if (const auto* cls = dynamic_cast<const ne::VariableNode*>(call.getObject())) {
                return member(Kind::Method, cls->getName());
            }
        }
        const ReceiverTypeResolver resolver(environment_, &doc_.ast, 0, 0, &scopes_.at(path));
        return member(Kind::Method, resolver.resolveTypeName(call.getObject(), name_));
    }

    // ---- the rest: declarations of functions, names of types, imports, annotations ----

    NameMeaning other(std::size_t token) const {
        const TT before = typeBefore(token);
        if (importAround(token)) return of(isBehindAs(token) ? Kind::Alias : Kind::Listed);
        if (before == TT::AT || before == TT::ANNOTATION || isAnnotationValue(token)) return of(Kind::Annotation);
        if (analysis::functionKeywordBefore(doc_.tokens, token) != kNoToken) {
            const std::string& type = types_.at(token);
            return type.empty() ? of(Kind::TopLevel) : member(Kind::Method, type);
        }
        if (before == TT::SCOPE && typeBefore(token, 2) == TT::IDENTIFIER) {
            const std::string type = utils::tokenText(&doc_, doc_.tokens[token - 2]);
            return member(typeAt(token + 1) == TT::LPAREN ? Kind::Method : Kind::Field, type);
        }
        if (before == TT::DOT || before == TT::QUESTION_DOT || before == TT::SCOPE) return of(Kind::Unknown);
        return typeName(token);
    }

    NameMeaning typeName(std::size_t token) const {
        if (const std::size_t declaration = typeParameters_.declarationFor(token); declaration != kNoToken) {
            NameMeaning meaning = of(Kind::TypeParameter);
            meaning.scope = declaration;
            return meaning;
        }
        if (isAlias()) return of(Kind::Alias);
        // Types are written with a capital letter; every other name was found above.
        return of(std::isupper(static_cast<unsigned char>(name_.front())) ? Kind::TopLevel : Kind::Unknown);
    }

    // Whether an import calls something by this name.
    bool isAlias() const { return aliases_.has(name_); }

    bool importAround(std::size_t token) const {
        const auto behind = std::upper_bound(imports_.begin(), imports_.end(), token,
            [](std::size_t at, const imports::ImportStatement& import) { return at < import.firstToken; });
        return behind != imports_.begin() && token <= std::prev(behind)->lastToken;
    }

    bool isBehindAs(std::size_t token) const {
        return token > 0 && utils::isNamed(doc_, doc_.tokens[token - 1], "as");
    }

    // `name` in `@Info(name = 3)` or in `annotation Info { int name = 0; }`.
    bool isAnnotationValue(std::size_t token) const {
        std::size_t open = brackets_.openerAround(token);
        while (typeAt(open) == TT::LBRACKET) open = brackets_.openerAround(open);
        if (open == kNoToken) return false;
        if (typeAt(open) == TT::LPAREN) return typeAt(token + 1) == TT::ASSIGN && typeBefore(open, 2) == TT::AT;
        const bool isDefault = typeBefore(token) == TT::ASSIGN || typeBefore(token) == TT::SCOPE;
        return typeBefore(open, 2) == TT::ANNOTATION && !isDefault;
    }

    const Document& doc_;
    const std::string& name_;
    bool isImported_;
    const std::shared_ptr<environment::Environment> environment_;
    analysis::ScopeResolver scopes_;
    const std::vector<imports::ImportStatement> imports_;
    const internal::ImportAliases aliases_;
    const analysis::EnclosingTypes types_;
    const analysis::TokenScopes brackets_;
    const analysis::TypeParameterScopes typeParameters_;
    std::vector<NameMeaning> meanings_;
    std::unordered_set<std::size_t> seen_;  // tokens
};

} // namespace

std::vector<NameMeaning> meaningsOf(const Document& doc, const std::string& name, bool isImported,
                                    const std::shared_ptr<environment::Environment>& environment) {
    if (!doc.tokenOffsets) return {};
    return Reader(doc, name, isImported, environment ? environment : doc.environment).read();
}

} // namespace mtype::lsp::callhier
