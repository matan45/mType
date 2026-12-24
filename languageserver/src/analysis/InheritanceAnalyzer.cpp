#include "InheritanceAnalyzer.hpp"

#include "TypeHierarchy.hpp"
#include "../DocumentManager.hpp"

#include "../../../mType/analysis/AbstractMethodCheck.hpp"
#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/InterfaceNode.hpp"
#include "../../../mType/ast/utils/ImportClosure.hpp"
#include "../../../mType/diagnostics/ExceptionConverter.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/ClassDefinition.hpp"
#include "../../../mType/environment/registry/InterfaceRegistry.hpp"
#include "../../../mType/errors/InheritanceException.hpp"

#include <string>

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
    }
}

void checkClass(const ClassNode& node, const analysis::TypeHierarchy& hierarchy,
                std::vector<diagnostics::Diagnostic>& out) {
    ::analysis::AbstractMethodCheck::ClassChain chain;
    hierarchy.forEachClass(node.getClassName(), [&chain](const analysis::ClassLink& link) {
        chain.push_back({link.cls, link.typeArgs});
        return true;
    });
    if (chain.empty()) return;

    // The walk ends at the root, at a parent that is not known or at the limit.
    const std::string next = hierarchy.parentOf(chain.back().cls->getName());
    if (next.empty()) {
        if (const auto error = ::analysis::AbstractMethodCheck::check(chain, node.getLocation())) {
            out.push_back(diagnostics::fromException(*error));
        }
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
                    checkClass(*cls, hierarchy, out);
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
