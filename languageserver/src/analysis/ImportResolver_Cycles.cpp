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

// Null when the file can't be read: nothing is known below it.
const std::vector<ImportResolver::NestedImport>* ImportResolver::importsOf(const std::string& path, const ImportWalk& walk) {
    if (path == walk.docPath) return &walk.docImports;
    const FileEntry* entry = loadEntry(path);
    return entry ? &entry->nestedImports : nullptr;
}

// The import that closes a circle at or below `import`.
std::optional<ImportResolver::NestedImport> ImportResolver::circularImportBelow(const NestedImport& import, ImportWalk& walk) {
    struct OpenFile {
        std::string path;
        const std::vector<NestedImport>* imports;
        std::size_t next = 0;
    };
    std::vector<OpenFile> open;  // each imported by the one before
    const NestedImport* current = &import;
    while (true) {
        if (current && walk.open.count(current->path) > 0) return *current;
        const auto* imports = current && walk.done.count(current->path) == 0 ? importsOf(current->path, walk) : nullptr;
        if (imports) {
            walk.open.insert(current->path);
            open.push_back({current->path, imports});
        }
        if (open.empty()) return std::nullopt;

        OpenFile& file = open.back();
        current = file.next < file.imports->size() ? &(*file.imports)[file.next++] : nullptr;
        if (current) continue;
        walk.open.erase(file.path);
        walk.done.insert(file.path);
        open.pop_back();
    }
}

} // namespace mtype::lsp
