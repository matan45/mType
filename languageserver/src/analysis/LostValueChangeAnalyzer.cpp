#include "LostValueChangeAnalyzer.hpp"

#include "../DocumentManager.hpp"

#include "../../../mType/diagnostics/ExceptionConverter.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/errors/TypeException.hpp"
#include "../../../mType/vm/compiler/validation/LostValueChangeCheck.hpp"

namespace mtype::lsp {

std::vector<diagnostics::Diagnostic> LostValueChangeAnalyzer::analyze(const Document& doc) {
    if (!doc.environment) return {};
    try {
        std::vector<diagnostics::Diagnostic> out;
        vm::compiler::validation::LostValueChangeCheck check(
            *doc.environment, [&out](const std::string& message, const ast::SourceLocation& location) {
                out.push_back(diagnostics::fromException(errors::TypeException(message, location)));
            });
        for (const auto& node : doc.ast) check.checkAll(node.get());
        return out;
    } catch (...) {
        return {}; // an analysis bug must never break parsing
    }
}

} // namespace mtype::lsp
