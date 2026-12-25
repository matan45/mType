#include "ImportResolver.hpp"
#include "../utils/ProjectPackages.hpp"
#include "../../../mType/ast/nodes/statements/ImportNode.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../../mType/diagnostics/DiagnosticBuilder.hpp"
#include "../../../mType/diagnostics/ErrorCodeRegistry.hpp"
#include "../../../mType/util/LibraryImportMessage.hpp"

#include <optional>

namespace mtype::lsp {

// MYT-757: `import lib` names a <Package> of the project the file is in.
void ImportResolver::reportUnknownLibrary(const Document& doc, const std::string& docPath, ImportSummary& summary) {
    const auto* program = doc.ast.empty()
        ? nullptr : dynamic_cast<const ast::nodes::statements::ProgramNode*>(doc.ast.front().get());
    if (!program) return;

    std::optional<ProjectPackages> packages;
    for (const auto& statement : program->getStatements()) {
        const auto* import = dynamic_cast<const ast::nodes::statements::ImportNode*>(statement.get());
        if (!import || !import->isLibraryImport()) continue;
        if (!packages) packages = ProjectPackages::above(docPath);
        if (!packages->certain) return;
        if (packages->names.count(import->getLibraryName())) continue;

        const std::string reason = packages->projectFound ? util::notAPackageOf(packages->projectName)
                                                          : util::NO_PROJECT_HAS_PACKAGE;
        // The compiler stops here, before it sees a problem of the types.
        summary.problems.clear();
        summary.problems.push_back(diagnostics::DiagnosticBuilder(diagnostics::codes::FileError)
            .withMessage(util::libraryImportMessage(import->getLibraryName(), reason))
            .withPrimary(import->getLocation())
            .withSourceException("FileException")
            .build());
        return;
    }
}

} // namespace mtype::lsp
