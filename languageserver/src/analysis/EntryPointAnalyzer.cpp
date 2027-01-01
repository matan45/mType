#include "EntryPointAnalyzer.hpp"

#include "../DocumentManager.hpp"

#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/utils/ImportClosure.hpp"
#include "../../../mType/diagnostics/ExceptionConverter.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/errors/TypeException.hpp"
#include "../../../mType/validation/AnnotationValidator.hpp"

namespace mtype::lsp {

std::vector<diagnostics::Diagnostic> EntryPointAnalyzer::analyze(const Document& doc) {
    if (!doc.environment) return {};
    try {
        std::vector<diagnostics::Diagnostic> out;
        for (const auto& root : doc.ast) {
            ast::utils::forEachStatementInClosure(root.get(), [&](const ast::ASTNode* statement) {
                const auto* cls = dynamic_cast<const ast::nodes::classes::ClassNode*>(statement);
                const auto entryPoint = cls ? cls->getAnnotation("EntryPoint") : nullptr;
                if (!entryPoint) return;
                try {
                    validation::AnnotationValidator::validateEntryPointAnnotation(
                        doc.environment->findClass(cls->getClassName()), entryPoint->getLocation());
                } catch (const errors::TypeException& error) {
                    out.push_back(diagnostics::fromException(error));
                }
            });
        }
        return out;
    } catch (...) {
        return {}; // an analysis bug must never break parsing
    }
}

} // namespace mtype::lsp
