#include "ImportResolver.hpp"
#include "../../../mType/ast/nodes/statements/ImportNode.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../../mType/diagnostics/DiagnosticBuilder.hpp"
#include "../../../mType/diagnostics/ErrorCodeRegistry.hpp"
#include "../../../mType/util/CircularImport.hpp"

// Circular imports. Split from ImportResolver.cpp, whose merge follows them to
// an end so that completion keeps working in the files of a circle.

namespace mtype::lsp {

// The compiler's walk of a document's imports: depth first, each file once.
struct ImportResolver::ImportWalk {
    const std::string& docPath;
    const std::vector<NestedImport>& docImports;  // from the text in the editor
    std::unordered_set<std::string> open;         // being imported
    std::unordered_set<std::string> done;
};

void ImportResolver::reportCircularImport(const Document& doc, const std::string& docPath, ImportSummary& summary) {
    using ast::nodes::statements::ImportNode;
    const auto* program = doc.ast.empty()
        ? nullptr : dynamic_cast<const ast::nodes::statements::ProgramNode*>(doc.ast.front().get());
    if (!program) return;

    std::vector<NestedImport> imports;
    for (const auto& statement : program->getStatements()) {
        const auto* import = dynamic_cast<const ImportNode*>(statement.get());
        if (!import || import->isLibraryImport()) continue;
        const std::string path = resolveTarget(docPath, import->getFilePath());
        if (path.empty()) continue;
        imports.push_back({path, import->getFilePath(), import->getLocation()});
    }

    ImportWalk walk{docPath, imports, {}, {}};
    for (const auto& import : imports) {
        const auto closing = circularImportBelow(import, walk);
        if (!closing) continue;
        const bool inDocument = closing->location.getFilename() == import.location.getFilename();
        // The compiler stops here, before it sees any other problem.
        summary.problems.clear();
        diagnostics::DiagnosticBuilder problem(diagnostics::codes::ImportCircularDependency);
        problem.withMessage(util::circularImportMessage(closing->written))
            .withPrimary(inDocument ? closing->location : import.location)
            .withSourceException("CircularImportException");
        // The compiler's place, if the document only leads there.
        if (!inDocument) problem.withSecondary(closing->location, "this import closes the circle");
        summary.problems.push_back(std::move(problem).build());
        return;
    }
}

// The import that closes a circle at or below `import`.
std::optional<ImportResolver::NestedImport> ImportResolver::circularImportBelow(const NestedImport& import, ImportWalk& walk) {
    if (walk.open.count(import.path) > 0) return import;
    if (walk.done.count(import.path) > 0) return std::nullopt;

    const std::vector<NestedImport>* nested = &walk.docImports;
    if (import.path != walk.docPath) {
        const FileEntry* entry = loadEntry(import.path);
        if (!entry) return std::nullopt;  // unreadable: nothing is known below it
        nested = &entry->nestedImports;
    }
    walk.open.insert(import.path);
    for (const auto& next : *nested) {
        if (auto closing = circularImportBelow(next, walk)) return closing;
    }
    walk.open.erase(import.path);
    walk.done.insert(import.path);
    return std::nullopt;
}

} // namespace mtype::lsp
