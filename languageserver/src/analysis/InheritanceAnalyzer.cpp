#include "InheritanceAnalyzer.hpp"

#include "TypeHierarchy.hpp"
#include "../DocumentManager.hpp"

#include "../../../mType/analysis/AbstractMethodCheck.hpp"
#include "../../../mType/analysis/InterfaceClauseCheck.hpp"
#include "../../../mType/analysis/OverrideAnnotationChecker.hpp"
#include "../../../mType/analysis/OverrideClaimCheck.hpp"
#include "../../../mType/analysis/ParentConstructorCheck.hpp"
#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/InterfaceNode.hpp"
#include "../../../mType/ast/utils/ImportClosure.hpp"
#include "../../../mType/diagnostics/ExceptionConverter.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/ClassDefinition.hpp"
#include "../../../mType/environment/registry/InterfaceRegistry.hpp"
#include "../../../mType/environment/registry/MethodDefinition.hpp"
#include "../../../mType/errors/InheritanceException.hpp"

#include <string>
#include <utility>

namespace mtype::lsp {

namespace {

using ast::nodes::classes::ClassNode;
using ast::nodes::classes::InterfaceNode;

void checkInterface(const InterfaceNode& node, const environment::Environment& environment,
                    std::vector<diagnostics::Diagnostic>& out) {
    const auto interfaces = environment.getInterfaceRegistry();
    if (interfaces && interfaces->isInheritanceTooDeep(node.getName())) {
        out.push_back(diagnostics::fromException(
            errors::InheritanceException::tooDeep(node.getName(), node.getLocation())));
        return;
    }
    const auto definition = environment.findInterface(node.getName());
    if (!definition) return;
    if (const auto error =
            ::analysis::InterfaceClauseCheck::oneMethodPerCount(environment, *definition, node.getLocation())) {
        out.push_back(diagnostics::fromException(*error));
    }
}

// MYT-750: what the class claims to override, and the interfaces it implements.
// `chain` ends at the root: every method above the class is known.
void checkOverrides(const ClassNode& node, const environment::Environment& environment,
                    const ::analysis::AbstractMethodCheck::ClassChain& chain,
                    std::vector<diagnostics::Diagnostic>& out) {
    for (const auto& [name, overloads] : chain.front().cls->getInstanceMethods()) {
        for (const auto& method : overloads) {
            const auto claim = method ? method->getAnnotation("Override") : nullptr;
            if (!claim) continue;
            if (const auto error =
                    ::analysis::OverrideClaimCheck::ofMethod(environment, chain, *method, claim->getLocation())) {
                out.push_back(diagnostics::fromException(*error));
            }
        }
    }
    if (const auto error =
            ::analysis::InterfaceClauseCheck::implementsOnce(environment, chain, node.getLocation())) {
        out.push_back(diagnostics::fromException(*error));
    }
}

// A generated constructor has no place, and is left out: an imported parent is
// not known when it is generated, so its `super(...)` may be missing here only.
void checkConstructors(const ClassNode& node, const runtimeTypes::klass::ClassDefinition& parent,
                       std::vector<diagnostics::Diagnostic>& out) {
    for (const auto& error : ::analysis::ParentConstructorCheck::check(node, parent)) {
        if (error.getLocation().isKnown()) out.push_back(diagnostics::fromException(error));
    }
}

void checkClass(const ClassNode& node, const analysis::TypeHierarchy& hierarchy,
                const environment::Environment& environment, std::vector<diagnostics::Diagnostic>& out) {
    ::analysis::AbstractMethodCheck::ClassChain chain;
    hierarchy.forEachClass(node.getClassName(), [&chain](const analysis::ClassLink& link) {
        chain.push_back({link.cls, link.typeArgs});
        return true;
    });
    if (chain.empty()) return;
    if (node.hasParentClass() && chain.size() > 1) checkConstructors(node, *chain[1].cls, out);

    // The walk ends at the root, at a parent that is not known or at the limit.
    const std::string next = hierarchy.parentOf(chain.back().cls->getName());
    if (next.empty()) {
        if (const auto error = ::analysis::AbstractMethodCheck::check(chain, node.getLocation())) {
            out.push_back(diagnostics::fromException(*error));
        }
        checkOverrides(node, environment, chain, out);
        // MYT-50: the methods that override one without saying so (MT-W2002).
        for (auto& warning : ::analysis::OverrideAnnotationChecker::check(chain)) out.push_back(std::move(warning));
    } else if (static_cast<int>(chain.size()) > analysis::TypeHierarchy::kMaxDepth && hierarchy.isKnownType(next)) {
        out.push_back(diagnostics::fromException(
            errors::InheritanceException::tooDeep(node.getClassName(), node.getLocation())));
    }
}

} // namespace

std::vector<diagnostics::Diagnostic> InheritanceAnalyzer::analyze(const Document& doc) {
    try {
        if (!doc.environment) return {};
        const analysis::TypeHierarchy hierarchy(*doc.environment);
        std::vector<diagnostics::Diagnostic> out;
        for (const auto& root : doc.ast) {
            ast::utils::forEachStatementInClosure(root.get(), [&](const ast::ASTNode* statement) {
                if (const auto* cls = dynamic_cast<const ClassNode*>(statement)) {
                    checkClass(*cls, hierarchy, *doc.environment, out);
                } else if (const auto* interface = dynamic_cast<const InterfaceNode*>(statement)) {
                    checkInterface(*interface, *doc.environment, out);
                }
            });
        }
        return out;
    } catch (...) {
        return {}; // an analysis bug must never break parsing
    }
}

} // namespace mtype::lsp
