#include "NameUses.hpp"

#include "CallSites.hpp"
#include "../analysis/DeclarationAtCursor.hpp"
#include "../analysis/ReceiverTypeResolver.hpp"
#include "../analysis/ScopeResolver.hpp"
#include "../analysis/TypeHierarchy.hpp"
#include "../analysis/TypeNames.hpp"
#include "../utils/LSPUtils.hpp"
#include "../../../mType/ast/nodes/classes/FieldNode.hpp"
#include "../../../mType/ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMemberAssignmentNode.hpp"
#include "../../../mType/ast/nodes/expressions/LambdaNode.hpp"
#include "../../../mType/ast/nodes/statements/AssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/BlockNode.hpp"
#include "../../../mType/ast/nodes/statements/CaseNode.hpp"
#include "../../../mType/ast/nodes/statements/CatchNode.hpp"
#include "../../../mType/ast/nodes/statements/DefaultCaseNode.hpp"
#include "../../../mType/ast/nodes/statements/ForEachNode.hpp"
#include "../../../mType/ast/nodes/statements/MatchCaseNode.hpp"
#include "../../../mType/ast/nodes/statements/MemberAssignmentNode.hpp"

#include <algorithm>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace mtype::lsp::callhier {

namespace {

using analysis::kNoToken;
using TT = token::TokenType;
using Kind = NameUse::Kind;

bool isUntyped(const ::ast::ASTNode* declaration) {
    const auto* assignment = dynamic_cast<const ns::AssignmentNode*>(declaration);
    return assignment && assignment->getVariableType() == value::ValueType::VOID;
}

// Where an assignment declares for the statements behind it (ScopeResolver).
bool isStatement(const AstPath& path) {
    const auto* parent = path.size() > 1 ? path[path.size() - 2] : nullptr;
    return dynamic_cast<const ns::BlockNode*>(parent) || dynamic_cast<const ns::CaseNode*>(parent)
        || dynamic_cast<const ns::DefaultCaseNode*>(parent);
}

class Collector {
public:
    Collector(const Document& doc, const std::string& name, bool isImported,
              const std::shared_ptr<environment::Environment>& environment)
        : doc_(doc), name_(name), isImported_(isImported), environment_(environment), scopes_(environment) {}

    std::vector<NameUse> collect() {
        forEachNode(doc_, [this](const AstPath& path) {
            if (!variable(path) && !variableOfStatement(path) && !parameters(path.back())) field(path);
        });
        importedNames();
        variablesOfConditions();
        return std::move(uses_);
    }

private:
    // ---- tokens ----

    // The token that starts at `loc`.
    std::size_t tokenAt(const ::errors::SourceLocation& loc) const {
        const auto place = [](const ::errors::SourceLocation& at) { return std::make_tuple(at.getLine(), at.getColumn()); };
        const auto& tokens = doc_.tokens;
        const auto it = std::lower_bound(tokens.begin(), tokens.end(), loc, [&](const token::Token& tok, const auto& at) {
            return place(tok.location) < place(at);
        });
        return it != tokens.end() && place(it->location) == place(loc) ? static_cast<std::size_t>(it - tokens.begin()) : kNoToken;
    }

    TT typeAt(std::size_t index) const { return index < doc_.tokens.size() ? doc_.tokens[index].type : TT::END; }
    bool isName(std::size_t index) const {
        return index < doc_.tokens.size() && utils::isNamed(doc_, doc_.tokens[index], name_);
    }

    // The next `type` from `index` on, before the statement or body ends.
    std::size_t next(std::size_t index, TT type) const {
        for (; index < doc_.tokens.size(); ++index) {
            if (typeAt(index) == type) return index;
            if (typeAt(index) == TT::SEMICOLON || typeAt(index) == TT::LBRACE) break;
        }
        return kNoToken;
    }

    // An assignment is placed at its name, or at its operator behind it; one
    // of `A::name` at `A` or its operator.
    std::size_t writtenName(const ::errors::SourceLocation& loc) const {
        const std::size_t at = tokenAt(loc);
        if (at == kNoToken || isName(at)) return at;
        if (typeAt(at + 1) == TT::SCOPE) return at + 2;
        return at > 0 ? at - 1 : kNoToken;
    }

    // ---- uses ----

    // The first use of a token counts: a declaration comes before the code
    // that an annotation such as @Getter puts at its place.
    void add(std::size_t token, NameUse use) {
        if (!isName(token) || !seen_.insert(token).second) return;
        use.token = token;
        use.isUntyped = isUntyped(use.declaration);
        uses_.push_back(std::move(use));
    }

    void addDeclaration(std::size_t token, const ::ast::ASTNode* node, bool isScriptVariable = false) {
        add(token, {0, Kind::Variable, true, isScriptVariable, node, ""});
    }

    void addField(std::size_t token, std::string owner, bool isDeclaration = false) {
        add(token, {0, Kind::Field, isDeclaration, false, nullptr, std::move(owner)});
    }

    // A name without a receiver.
    void addPlain(const AstPath& path, std::size_t token) {
        if (!isName(token)) return;
        callableOf_[token] = enclosingCallable(path);
        const auto& scope = scopes_.at(path);
        const auto* binding = scope.find(name_);
        if (binding && !(isImported_ && isUntyped(binding->declaration))) {
            add(token, {0, Kind::Variable, false, binding->global, binding->declaration, ""});
        } else if (std::string owner = plainFieldOwner(scope); !owner.empty()) {
            addField(token, std::move(owner));
        } else {
            add(token, {});
        }
    }

    // ---- nodes ----

    // `name`, `A::name`, a call of the lambda in `name`.
    bool variable(const AstPath& path) {
        const auto* node = path.back();
        if (const auto* call = dynamic_cast<const nf::FunctionCallNode*>(node)) {
            if (call->getFunctionName() == name_ && scopes_.at(path).find(name_)) {
                const Position at = callNameRange(doc_, *call).start;
                addPlain(path, analysis::identifierTokenAt(doc_.tokens, at.line, at.character));
            }
            return true;
        }
        const auto* read = dynamic_cast<const ne::VariableNode*>(node);
        if (!read) return false;
        if (read->getName() == name_) {
            addPlain(path, tokenAt(read->getLocation()));
        } else if (isStaticField(read->getName())) {
            addField(writtenName(read->getLocation()), staticOwner(read->getName()));
        }
        return true;
    }

    // What an assignment, a for-each, a catch or a match arm declares or writes.
    bool variableOfStatement(const AstPath& path) {
        const auto* node = path.back();
        if (const auto* assignment = dynamic_cast<const ns::AssignmentNode*>(node)) {
            assigned(path, *assignment);
        } else if (const auto* loop = dynamic_cast<const ns::ForEachNode*>(node)) {
            if (loop->getVariableName() == name_) addDeclaration(tokenAt(loop->getLocation()), loop);
        } else if (const auto* handler = dynamic_cast<const ns::CatchNode*>(node)) {
            if (handler->getVariableName() != name_) return true;
            const std::size_t end = next(tokenAt(handler->getLocation()), TT::RPAREN);
            if (end != kNoToken) addDeclaration(end - 1, handler);
        } else if (const auto* arm = dynamic_cast<const ns::MatchCaseNode*>(node)) {
            if (arm->getPatternKind() != ns::PatternKind::TYPE || arm->getBindingName() != name_) return true;
            const std::size_t arrow = next(tokenAt(arm->getLocation()), TT::ARROW);
            if (arrow != kNoToken) addDeclaration(arrow - 1, arm);
        } else {
            return false;
        }
        return true;
    }

    void assigned(const AstPath& path, const ns::AssignmentNode& node) {
        const std::string& written = node.getVariableName();
        if (isStaticField(written)) {
            addField(writtenName(node.getLocation()), staticOwner(written));
        } else if (written != name_) {
            return;
        } else if (!isUntyped(&node)) {
            addDeclaration(writtenName(node.getLocation()), &node, path.size() == 2);
        } else if (!isImported_ && isStatement(path) && (scopes_.at(path), scopes_.declares(node))) {
            const std::size_t token = writtenName(node.getLocation());
            addDeclaration(token, &node);
            callableOf_[token] = enclosingCallable(path);
        } else {
            const std::size_t token = writtenName(node.getLocation());
            addPlain(path, token);
            const bool isUnbound = !uses_.empty() && uses_.back().token == token && uses_.back().kind == Kind::Unbound;
            if (isUnbound && !isImported_ && !isStatement(path)) assignedInConditions_.insert(enclosingCallable(path));
        }
    }

    // `while ((x = next()) != null) {}` declares `x` for the rest of the
    // function, which the scopes, that know only a statement `x = 1;`, miss.
    void variablesOfConditions() {
        for (auto& use : uses_) {
            const auto callable = callableOf_.find(use.token);
            if (callable == callableOf_.end() || !callable->second || !assignedInConditions_.count(callable->second)) continue;
            if (use.kind != Kind::Unbound && !use.isUntyped) continue;
            use.kind = Kind::Variable;
            use.declaration = callable->second;
            use.isUntyped = true;
        }
    }

    // The parameters of a function, method, constructor or lambda.
    bool parameters(const ::ast::ASTNode* node) {
        if (const auto* lambda = dynamic_cast<const ne::LambdaNode*>(node)) {
            const std::size_t start = tokenAt(lambda->getLocation());
            if (isName(start)) addDeclaration(start, lambda);
            if (typeAt(start) == TT::LPAREN) parameterNames(start, lambda, true);
            return true;
        }
        std::string callable;
        if (const auto* function = dynamic_cast<const nf::FunctionNode*>(node)) callable = function->getName();
        else if (const auto* method = dynamic_cast<const nc::MethodNode*>(node)) callable = method->getName();
        else if (!dynamic_cast<const nc::ConstructorNode*>(node)) return false;

        const std::size_t open = next(tokenAt(node->getLocation()), TT::LPAREN);
        if (open == kNoToken || open == 0) return true;
        // Not the method of an annotation, which is placed at a class or a field.
        const auto& before = doc_.tokens[open - 1];
        const bool isWritten = callable.empty() ? before.type == TT::CONSTRUCTOR : utils::isNamed(doc_, before, callable);
        if (isWritten) parameterNames(open, node, false);
        return true;
    }

    // From the `(` at `open`: `Map<K, V> name` in a declaration, `name` or
    // `name: Map<K, V>` in a lambda.
    void parameterNames(std::size_t open, const ::ast::ASTNode* node, bool nameFirst) {
        int depth = 0;
        for (std::size_t i = open; i < doc_.tokens.size(); ++i) {
            const TT type = typeAt(i);
            if (type == TT::LPAREN || type == TT::LBRACKET || type == TT::LESS) ++depth;
            if (type == TT::RPAREN || type == TT::RBRACKET || type == TT::GREATER) --depth;
            if (type == TT::RIGHT_SHIFT) depth -= 2;
            if (depth == 0) return;
            const TT beside = typeAt(nameFirst ? i - 1 : i + 1);
            if (depth == 1 && (beside == TT::COMMA || beside == (nameFirst ? TT::LPAREN : TT::RPAREN))) {
                addDeclaration(i, node);
            }
        }
    }

    void field(const AstPath& path) {
        const auto* node = path.back();
        if (const auto* declared = dynamic_cast<const nc::FieldNode*>(node)) {
            const auto* cls = enclosingType(path).cls;
            if (cls && declared->getName() == name_) addField(tokenAt(declared->getLocation()), cls->getClassName(), true);
        } else if (const auto* read = dynamic_cast<const nc::MemberAccessNode*>(node)) {
            if (read->getMemberName() == name_) memberOf(path, read->getObject(), tokenAt(read->getLocation()));
        } else if (const auto* write = dynamic_cast<const ns::MemberAssignmentNode*>(node)) {
            if (write->getMemberName() == name_) memberOf(path, write->getObject(), writtenName(write->getLocation()));
        } else if (const auto* inherited = dynamic_cast<const nc::SuperMemberAccessNode*>(node)) {
            const std::size_t at = tokenAt(inherited->getLocation());
            if (inherited->getMemberName() == name_ && at != kNoToken) addField(at + 2, superOwner(path));
        } else if (const auto* set = dynamic_cast<const nc::SuperMemberAssignmentNode*>(node)) {
            if (set->getMemberName() == name_) addField(writtenName(set->getLocation()), superOwner(path));
        }
    }

    void memberOf(const AstPath& path, const ::ast::ASTNode* receiver, std::size_t token) {
        const ReceiverTypeResolver resolver(environment_, &doc_.ast, 0, 0, &scopes_.at(path));
        const std::string type = resolver.resolveTypeName(receiver, name_);
        if (isBuiltIn(type)) add(token, {0, Kind::BuiltIn});
        else addField(token, type.empty() ? "" : ownerOf(type));
    }

    // `import { name } from "..."`.
    void importedNames() {
        bool inImport = false;
        for (std::size_t i = 0; i < doc_.tokens.size(); ++i) {
            const TT type = typeAt(i);
            if (type == TT::IMPORT) inImport = true;
            if (type == TT::FROM || type == TT::SEMICOLON) inImport = false;
            if (inImport && (typeAt(i + 1) == TT::COMMA || typeAt(i + 1) == TT::RBRACE)) add(i, {});
        }
    }

    // ---- owners of fields ----

    bool isStaticField(const std::string& written) const {
        const std::size_t scope = written.rfind("::");
        return scope != std::string::npos && written.compare(scope + 2, std::string::npos, name_) == 0;
    }

    std::string staticOwner(const std::string& written) const { return ownerOf(written.substr(0, written.rfind("::"))); }

    std::string superOwner(const AstPath& path) const {
        const auto* cls = enclosingType(path).cls;
        return cls && environment_ ? ownerOf(analysis::TypeHierarchy(*environment_).superTypeOf(cls->getClassName())) : "";
    }

    // The class that declares the field `name_` of a `type`.
    std::string ownerOf(const std::string& type) const {
        if (environment_) {
            const analysis::TypeHierarchy hierarchy(*environment_);
            for (const auto members : {analysis::MemberScope::Instance, analysis::MemberScope::Static}) {
                if (const auto hit = hierarchy.fieldNamed(type, name_, members)) return hit->owner;
            }
        }
        return analysis::TypeHierarchy::baseName(type);
    }

    // The same for a bare `name_`; "" when it is no field.
    std::string plainFieldOwner(const analysis::CompletionScope& scope) const {
        const ReceiverTypeResolver resolver(environment_, &doc_.ast, 0, 0, &scope);
        if (const auto hit = resolver.bareFieldHit(name_)) return hit->owner;
        // In the initial value of another field.
        if (!scope.enclosingClass || scope.enclosingCallable) return "";
        const auto& fields = scope.enclosingClass->getFields();
        const bool isOwn = std::any_of(fields.begin(), fields.end(), [this](const auto& node) {
            const auto* declared = dynamic_cast<const nc::FieldNode*>(node.get());
            return declared && declared->getName() == name_;
        });
        return isOwn ? scope.enclosingClass->getClassName() : "";
    }

    const Document& doc_;
    const std::string& name_;
    bool isImported_;
    const std::shared_ptr<environment::Environment> environment_;
    analysis::ScopeResolver scopes_;
    std::vector<NameUse> uses_;
    std::unordered_set<std::size_t> seen_;  // tokens
    std::unordered_map<std::size_t, const ::ast::ASTNode*> callableOf_;  // tokens → the function around
    std::unordered_set<const ::ast::ASTNode*> assignedInConditions_;     // functions
};

} // namespace

bool isBuiltIn(const std::string& type) {
    static const std::unordered_set<std::string> primitives = {"int", "float", "bool", "string", "void"};
    return analysis::isArrayTypeName(type) || primitives.count(type) > 0;
}

std::vector<NameUse> usesOf(const Document& doc, const std::string& name, bool isImported,
                            const std::shared_ptr<environment::Environment>& environment) {
    return Collector(doc, name, isImported, environment ? environment : doc.environment).collect();
}

const NameUse* useAt(const Document& doc, const std::vector<NameUse>& uses, const Position& pos) {
    const std::size_t token = analysis::identifierTokenAt(doc.tokens, pos.line, pos.character);
    const auto it = std::find_if(uses.begin(), uses.end(), [token](const NameUse& use) { return use.token == token; });
    return it == uses.end() ? nullptr : &*it;
}

bool meansTheSame(const NameUse& a, const NameUse& b) {
    if (a.kind != b.kind) return false;
    // As with calls: a receiver of unknown type may have any class.
    if (a.kind == Kind::Field) return a.owner == b.owner || a.owner.empty() || b.owner.empty();
    return a.declaration == b.declaration;
}

} // namespace mtype::lsp::callhier
