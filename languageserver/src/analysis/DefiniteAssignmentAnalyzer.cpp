#include "DefiniteAssignmentAnalyzer.hpp"

#include "../DocumentManager.hpp"

#include "../../../mType/diagnostics/ExceptionConverter.hpp"
#include "../../../mType/errors/TypeException.hpp"
#include "../../../mType/vm/compiler/validation/DefiniteAssignmentPass.hpp"

namespace mtype::lsp {

std::vector<diagnostics::Diagnostic> DefiniteAssignmentAnalyzer::analyze(const Document& doc) {
    try {
        std::vector<diagnostics::Diagnostic> out;
        vm::compiler::validation::DefiniteAssignmentPass pass(
            [&out](const std::string& message, const ast::SourceLocation& location) {
                out.push_back(diagnostics::fromException(errors::TypeException(message, location)));
            });
        for (const auto& node : doc.ast) pass.run(node.get());
        return out;
    } catch (...) {
        return {}; // an analysis bug must never break parsing
    }
}

} // namespace mtype::lsp
