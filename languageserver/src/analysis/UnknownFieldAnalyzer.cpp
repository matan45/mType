#include "UnknownFieldAnalyzer.hpp"

#include "AstPositionIndex.hpp"
#include "CompletionScope.hpp"
#include "DeclaredTypes.hpp"
#include "ReceiverTypeResolver.hpp"
#include "ScopeResolver.hpp"
#include "TypeHierarchy.hpp"
#include "TypeNames.hpp"
#include "../DocumentManager.hpp"

#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../../mType/ast/nodes/classes/NewNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMemberAssignmentNode.hpp"
#include "../../../mType/ast/nodes/expressions/CastExpression.hpp"
#include "../../../mType/ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../mType/ast/nodes/expressions/StringNode.hpp"
#include "../../../mType/ast/nodes/expressions/VariableNode.hpp"
#include "../../../mType/ast/nodes/statements/AssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../mType/diagnostics/ExceptionConverter.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/ClassDefinition.hpp"
#include "../../../mType/environment/registry/MethodDefinition.hpp"
#include "../../../mType/errors/FieldNotFoundException.hpp"
#include "../../../mType/errors/TypeException.hpp"
#include "../../../mType/types/TypeConversionUtils.hpp"
#include "../../../mType/vm/compiler/validation/UnknownFieldText.hpp"

#include <set>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

namespace mtype::lsp {

namespace {

using ast::nodes::classes::ClassNode;
using ast::nodes::classes::MemberAccessNode;
using ast::nodes::classes::MethodCallNode;
using ast::nodes::expressions::VariableNode;
using vm::compiler::validation::UnknownFieldText;

// A field access of the document, whatever the syntax.
struct FieldUse {
    const ast::ASTNode* receiver = nullptr;  // null for `Class::f` and `super.f`
    std::string typeName;                    // the type searched for those
    std::string field;
};

class FieldUseWalker {
public:
    explicit FieldUseWalker(const Document& doc)
        : doc_(doc), hierarchy_(*doc.environment) {}

    std::vector<diagnostics::Diagnostic> run() {
        for (const auto& root : doc_.ast) visit(root.get());
        return std::move(out_);
    }

private:
    const Document& doc_;
    const analysis::TypeHierarchy hierarchy_;
    std::vector<const ast::ASTNode*> path_;  // root -> the node being visited
    std::set<std::tuple<int, int, std::string>> reported_;
    std::vector<diagnostics::Diagnostic> out_;

    void visit(const ast::ASTNode* node) {
        if (!node) return;
        path_.push_back(node);
        const FieldUse use = fieldUseOf(node);
        if (use.receiver) {
            checkReceiver(use, node->getLocation());
        } else if (!use.typeName.empty()) {
            checkClass(use.typeName, use.field, node->getLocation());
        }
        forEachChild(node, [this](const ast::ASTNode* child) {
            visit(child);
            return false;
        });
        path_.pop_back();
    }

    FieldUse fieldUseOf(const ast::ASTNode* node) const {
        if (auto* access = dynamic_cast<const MemberAccessNode*>(node)) {
            if (!access->getIsStaticAccess()) return {access->getObject(), "", access->getMemberName()};
            auto* owner = dynamic_cast<const VariableNode*>(access->getObject());
            return {nullptr, owner ? owner->getName() : "", access->getMemberName()};
        }
        if (auto* store = dynamic_cast<const ast::nodes::statements::MemberAssignmentNode*>(node)) {
            return {store->getObject(), "", store->getMemberName()};
        }
        if (auto* access = dynamic_cast<const ast::nodes::classes::SuperMemberAccessNode*>(node)) {
            return {nullptr, superType(), access->getMemberName()};
        }
        if (auto* store = dynamic_cast<const ast::nodes::classes::SuperMemberAssignmentNode*>(node)) {
            return {nullptr, superType(), store->getMemberName()};
        }
        if (auto* variable = dynamic_cast<const VariableNode*>(node)) return qualifiedUse(variable->getName());
        if (auto* store = dynamic_cast<const ast::nodes::statements::AssignmentNode*>(node)) {
            return qualifiedUse(store->getVariableName());
        }
        return {};
    }

    static FieldUse qualifiedUse(const std::string& name) {
        const auto scope = name.rfind("::");
        if (scope == std::string::npos) return {};
        return {nullptr, name.substr(0, scope), name.substr(scope + 2)};
    }

    std::string superType() const {
        for (auto it = path_.rbegin(); it != path_.rend(); ++it) {
            if (auto* cls = dynamic_cast<const ClassNode*>(*it)) return hierarchy_.superTypeOf(cls->getClassName());
        }
        return "";
    }

    void checkReceiver(const FieldUse& use, const errors::SourceLocation& location) {
        const auto scope = analysis::resolveScope(path_, doc_.environment);
        const ReceiverTypeResolver resolver(doc_.environment, &doc_.ast, 0, 0, &scope);
        if (!isCertain(use.receiver, resolver, scope)) return;
        auto declared = resolver.resolve(use.receiver);
        if (!declared) declared = analysis::literalTypeOf(use.receiver);  // "abc".length
        if (!declared) return;
        const std::string type = analysis::typeNameOf(declared);
        const auto bounds = resolver.memberTypes(declared);
        if (bounds.size() != 1 || bounds.front() != declared) {
            checkTypeParameter(analysis::TypeHierarchy::baseName(type), bounds, use.field, location);
        } else if (analysis::isArrayTypeName(type)) {
            if (use.field != "length") report(errors::FieldNotFoundException(use.field, type, location));
        } else {
            const std::string box = boxed(type);
            // A primitive has its box's fields, and none without the box.
            if (box != type && !hierarchy_.findClass(box)) {
                report(errors::FieldNotFoundException(use.field, box, location));
            } else {
                checkType(box, use.field, location);
            }
        }
    }

    // The type parameter has the fields of its bounds.
    void checkTypeParameter(const std::string& parameter, const std::vector<types::UnifiedTypePtr>& bounds,
                            const std::string& field, const errors::SourceLocation& location) {
        // `length` of a type parameter is an array's, read at run time.
        if (field == "length") return;
        std::string names;
        for (const auto& bound : bounds) {
            const std::string name = types::TypeConversionUtils::stripNullable(analysis::typeNameOf(bound));
            if (!isComplete(name) || declaresField(name, field)) return;
            names += (names.empty() ? "" : " & ") + name;
        }
        report(errors::TypeException(UnknownFieldText::onTypeParameter(field, parameter, names), location));
    }

    void checkType(const std::string& type, const std::string& field, const errors::SourceLocation& location) {
        const std::string name = analysis::TypeHierarchy::baseName(type);
        if (hierarchy_.findClass(name)) {
            if (name != "Object" || field != "length") checkClass(name, field, location);
        } else if (hierarchy_.findInterface(name)) {
            report(errors::TypeException(UnknownFieldText::onInterface(field, name), location));
        }
    }

    void checkClass(const std::string& type, const std::string& field, const errors::SourceLocation& location) {
        const std::string name = analysis::TypeHierarchy::baseName(type);
        // The compiler has no class for a promise and leaves it to run time.
        if (name == "Promise" || !hierarchy_.findClass(name) || !isComplete(name) || declaresField(name, field)) return;
        report(errors::FieldNotFoundException(field, name, location));
    }

    // An access is a node of its own on each side of `C::f += 1`.
    template <typename Error>
    void report(const Error& error) {
        auto diagnostic = diagnostics::fromException(error);
        const auto& start = diagnostic.primarySpan.start;
        if (reported_.insert({start.getLine(), start.getColumn(), diagnostic.message}).second) {
            out_.push_back(std::move(diagnostic));
        }
    }

    // Own or inherited, static or not: an object reads both.
    bool declaresField(const std::string& type, const std::string& field) const {
        bool found = false;
        hierarchy_.forEachClass(type, [&](const analysis::ClassLink& link) {
            found = link.cls->getField(field) != nullptr;
            return !found;
        });
        return found;
    }

    // Whether every ancestor could be read.
    bool isComplete(const std::string& type) const {
        bool complete = hierarchy_.isKnownType(type);
        hierarchy_.forEachClass(type, [&](const analysis::ClassLink& link) {
            const std::string& parent = link.cls->getParentClassName();
            complete = complete && (parent.empty() || hierarchy_.isKnownType(parent));
            return complete;
        });
        return complete;
    }

    static std::string boxed(const std::string& type) {
        static const std::unordered_map<std::string, std::string> boxes = {
            {"int", "Int"}, {"float", "Float"}, {"string", "String"}, {"bool", "Bool"}};
        const auto box = boxes.find(type);
        return box == boxes.end() ? type : box->second;
    }

    bool isCertain(const ast::ASTNode* node, const ReceiverTypeResolver& resolver,
                   const analysis::CompletionScope& scope) const {
        if (auto* variable = dynamic_cast<const VariableNode*>(node)) {
            const auto* binding = scope.find(variable->getName());
            return !binding || !binding->initializer || isCertain(binding->initializer, resolver, scope);
        }
        if (auto* access = dynamic_cast<const MemberAccessNode*>(node)) {
            return access->getIsStaticAccess() || isCertain(access->getObject(), resolver, scope);
        }
        if (auto* element = dynamic_cast<const ast::nodes::expressions::IndexAccessNode*>(node)) {
            return isCertain(element->getCollection(), resolver, scope);
        }
        if (auto* call = dynamic_cast<const MethodCallNode*>(node)) {
            return !call->getIsStaticCall() && isCertain(call->getObject(), resolver, scope)
                && meansOneMethod(resolver.resolveTypeName(call->getObject(), call->getMethodName()),
                                  call->getMethodName());
        }
        return dynamic_cast<const ast::nodes::classes::NewNode*>(node)
            || dynamic_cast<const ast::nodes::classes::SuperMemberAccessNode*>(node)
            || dynamic_cast<const ast::nodes::expressions::CastExpression*>(node)
            || dynamic_cast<const ast::nodes::expressions::StringNode*>(node);
    }

    // The resolver picks an overload by its number of arguments alone when it
    // does not know their types, and does not infer the type arguments of a
    // generic method.
    bool meansOneMethod(const std::string& type, const std::string& method) const {
        const auto hits = hierarchy_.methodsNamed(type, method, analysis::MemberScope::Instance);
        return hits.size() == 1 && hits.front().method
            && hits.front().method->getGenericTypeParameters().empty();
    }
};

} // namespace

std::vector<diagnostics::Diagnostic> UnknownFieldAnalyzer::analyze(const Document& doc) {
    try {
        if (!doc.environment) return {};
        return FieldUseWalker(doc).run();
    } catch (...) {
        return {}; // an analysis bug must never break parsing
    }
}

} // namespace mtype::lsp
