#include "BoundAnalyzer.hpp"

#include "../DocumentManager.hpp"

#include "../../../mType/diagnostics/ExceptionConverter.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/errors/TypeException.hpp"
#include "../../../mType/vm/compiler/validation/TypeUseBoundsPass.hpp"

namespace mtype::lsp {

std::vector<diagnostics::Diagnostic> BoundAnalyzer::analyze(const Document& doc) {
    try {
        if (!doc.environment) return {};
        std::vector<diagnostics::Diagnostic> out;
        vm::compiler::validation::TypeUseBoundsPass pass(
            *doc.environment,
            [&out](const vm::compiler::types::TypeArgumentViolation& violation, const ast::SourceLocation& location) {
                out.push_back(diagnostics::fromException(errors::TypeException(violation.message, location)));
            });
        for (const auto& node : doc.ast) pass.run(node.get());
        return out;
    } catch (...) {
        return {}; // an analysis bug must never break parsing
    }
}

} // namespace mtype::lsp
