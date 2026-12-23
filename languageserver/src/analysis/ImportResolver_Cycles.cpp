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
    std::vector<errors::SourceLocation> places;
    for (const auto& statement : program->getStatements()) {
        const auto* import = dynamic_cast<const ImportNode*>(statement.get());
        if (!import || import->isLibraryImport()) continue;
        const std::string path = resolveTarget(docPath, import->getFilePath());
        if (path.empty()) continue;
        imports.push_back({path, import->getFilePath()});
        places.push_back(import->getLocation());
    }

    ImportWalk walk{docPath, imports, {}, {}};
    for (std::size_t i = 0; i < imports.size(); ++i) {
        const auto closing = circularImportBelow(imports[i], walk);
        if (!closing) continue;
        // The compiler stops here, before it sees any other problem.
        summary.problems.clear();
        summary.problems.push_back(diagnostics::DiagnosticBuilder(diagnostics::codes::InternalError)
            .withMessage(util::circularImportMessage(*closing))
            .withPrimary(places[i])
            .withSourceException("ImportResolver")
            .build());
        return;
    }
}

// The import that closes a circle at or below `import`, as written.
std::optional<std::string> ImportResolver::circularImportBelow(const NestedImport& import, ImportWalk& walk) {
    if (walk.open.count(import.path) > 0) return import.written;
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
