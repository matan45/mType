#include "ImportResolver.hpp"
#include "../utils/UriUtils.hpp"
#include "../../../mType/ast/nodes/statements/ImportNode.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../../mType/ast/utils/ReflectionDeclarations.hpp"
#include "../../../mType/diagnostics/ExceptionConverter.hpp"
#include "../../../mType/errors/DuplicateDeclarationException.hpp"
#include "../../../mType/errors/DuplicateSignatureException.hpp"

#include <algorithm>

// MYT-718 - one name declared twice in a document and the files it imports.
// The parser reports it within one file, for types; the compiler's registrars
// report it across files, and so does this. Split from ImportResolver.cpp.

namespace mtype::lsp {

namespace {

using errors::SourceLocation;
using util::DeclaredType;

const char* kindOf(const DeclaredType& type) {
    return type.isInterface ? "interface" : "class";
}

SourceLocation placeOf(const DeclaredType& type) {
    return SourceLocation(type.file, type.line, type.column);
}

// As InterfaceRegistrar: an interface that repeats the first one's declaration
// is accepted (MYT-598).
bool clashes(const DeclaredType& a, const DeclaredType& b) {
    return a.name == b.name && !(a.isInterface && b.isInterface && a.shape == b.shape);
}

const ast::nodes::statements::ProgramNode* programOf(const Document& doc) {
    return doc.ast.empty() ? nullptr
                           : dynamic_cast<const ast::nodes::statements::ProgramNode*>(doc.ast.front().get());
}

} // namespace

std::vector<std::string> ImportResolver::importedFiles(const std::string& docPath,
                                                       const std::unordered_set<std::string>& visited) const {
    std::vector<std::string> files;
    for (const auto& file : visited) {
        if (file != docPath && project_->entries.count(file)) files.push_back(file);
    }
    std::sort(files.begin(), files.end());  // the same pair is reported on every parse
    return files;
}

void ImportResolver::reportDuplicateFunctions(const Document& doc, const std::string& docPath,
                                              const std::unordered_set<std::string>& visited, ImportSummary& summary) {
    const auto* program = programOf(doc);
    if (!program || !summary.problems.empty()) return;

    std::unordered_map<std::string, SourceLocation> declared;  // by name and signature
    const auto duplicate = [&declared](const analysis::DeclaredFunction& function, const SourceLocation& at) {
        const auto [first, added] = declared.emplace(function.name + "/" + function.signature, function.place);
        return added ? std::nullopt : std::optional(diagnostics::fromException(errors::DuplicateSignatureException(
            "function", function.name, function.signature, first->second, at)));
    };
    std::optional<diagnostics::Diagnostic> amongImports;
    for (const auto& file : importedFiles(docPath, visited)) {
        for (const auto& function : project_->entries.at(file).functions) {
            const auto found = duplicate(function, function.place);
            const auto at = found && !amongImports ? importThatBrings(*program, docPath, file) : std::nullopt;
            if (at) amongImports = duplicate(function, *at);
        }
    }
    for (const auto& own : analysis::declaredFunctions(*program)) {
        if (auto found = duplicate(own, own.place)) summary.problems.push_back(std::move(*found));
    }
    if (amongImports && summary.problems.empty()) summary.problems.push_back(std::move(*amongImports));
}

void ImportResolver::reportDuplicateTypes(const Document& doc, const std::string& docPath,
                                          const std::unordered_set<std::string>& visited, ImportSummary& summary) {
    const auto* program = programOf(doc);
    if (!program || !summary.problems.empty()) return;

    std::unordered_map<std::string, DeclaredType> imported;
    std::optional<diagnostics::Diagnostic> amongImports;
    for (const auto& file : importedFiles(docPath, visited)) {
        for (const auto& type : project_->entries.at(file).types) {
            const auto [first, added] = imported.emplace(type.name, type);
            if (added || amongImports || !clashes(first->second, type)) continue;
            const auto at = importThatBrings(*program, docPath, file);
            if (!at) continue;
            amongImports = diagnostics::fromException(errors::DuplicateDeclarationException(
                kindOf(type), type.name, placeOf(first->second), *at, kindOf(first->second)));
        }
    }
    for (const auto& own : ast::utils::declaredTypes(*program)) {
        const auto it = imported.find(own.name);
        if (it == imported.end() || !clashes(it->second, own)) continue;
        summary.problems.push_back(diagnostics::fromException(errors::DuplicateDeclarationException(
            kindOf(own), own.name, placeOf(it->second), placeOf(own), kindOf(it->second))));
    }
    // Neither file is this one: shown at the import that brings the second.
    if (amongImports && summary.problems.empty()) summary.problems.push_back(std::move(*amongImports));
}

std::optional<SourceLocation> ImportResolver::importThatBrings(const ast::nodes::statements::ProgramNode& program,
                                                               const std::string& docPath, const std::string& file) {
    std::unordered_set<std::string> visited;  // none of them leads to `file`
    for (const auto& statement : program.getStatements()) {
        const auto* import = dynamic_cast<const ast::nodes::statements::ImportNode*>(statement.get());
        if (!import || import->isLibraryImport()) continue;
        bool found = false;
        forEachImportedFile(resolveTarget(docPath, import->getFilePath()), visited,
                            [&](const std::string& path, const FileEntry* entry) {
                                found = entry && path == file;
                                return !found;
                            });
        if (found) return import->getLocation();
    }
    return std::nullopt;
}

} // namespace mtype::lsp
