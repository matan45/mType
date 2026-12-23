#include "ImportResolver.hpp"
#include "../utils/ImportPathResolver.hpp"
#include "../utils/UriUtils.hpp"
#include "../../../mType/ast/nodes/classes/InterfaceNode.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../../mType/ast/utils/ReflectionDeclarations.hpp"
#include "../../../mType/diagnostics/DiagnosticBuilder.hpp"
#include "../../../mType/diagnostics/ErrorCodeRegistry.hpp"
#include "../../../mType/optimizer/passes/proxy/ProxyPolicy.hpp"
#include "../../../mType/util/StandardLibraryRoots.hpp"

#include <algorithm>
#include <cctype>
#include <map>
#include <regex>

// MYT-718 — getClass() without an import of lib/reflect. Split from
// ImportResolver.cpp, which owns the written imports. The search order, the
// rules and the messages are the compiler's (mType/util).

namespace mtype::lsp {

namespace {

using errors::SourceLocation;

const ast::nodes::statements::ProgramNode* programOf(const Document& doc) {
    return doc.ast.empty() ? nullptr
                           : dynamic_cast<const ast::nodes::statements::ProgramNode*>(doc.ast.front().get());
}

// Half-typed code (`p.getClass().`, or a bare `getClass().` in a method) has
// no AST that shows the call. A declaration of that name is not a call.
bool textCallsGetClass(const std::string& content) {
    if (content.find("getClass") == std::string::npos) return false;
    static const std::regex use("(function\\s+)?\\bgetClass\\s*\\(\\s*\\)");
    const std::sregex_iterator uses(content.begin(), content.end(), use);
    return std::any_of(uses, std::sregex_iterator(), [](const std::smatch& match) { return !match[1].matched; });
}

// Just past the word that starts at `start` (1-based line and column).
SourceLocation wordEnd(const std::string& content, const SourceLocation& start) {
    std::size_t offset = 0;
    for (int line = 1; line < start.getLine() && offset != std::string::npos; ++line) {
        offset = content.find('\n', offset);
        if (offset != std::string::npos) ++offset;
    }
    int length = 0;
    if (offset != std::string::npos) {
        offset += static_cast<std::size_t>(std::max(0, start.getColumn() - 1));
        while (offset + length < content.size()
               && (std::isalnum(static_cast<unsigned char>(content[offset + length])) || content[offset + length] == '_')) {
            ++length;
        }
    }
    return SourceLocation(start.getFilename(), start.getLine(), start.getColumn() + std::max(1, length));
}

diagnostics::DiagnosticBuilder problemAt(const Document& doc, const SourceLocation& start, const std::string& message) {
    diagnostics::DiagnosticBuilder builder(diagnostics::codes::TypeGeneric);
    builder.withMessage(message).withPrimaryRange(start, wordEnd(doc.content, start));
    return builder;
}

// The declaration when it is in the document, else the call when that is;
// a clash between two other files is shown when one of them is opened.
std::optional<SourceLocation> placeOfClash(const Document& doc, const util::LibraryNameClash& clash,
                                           const std::optional<SourceLocation>& docCall) {
    if (clash.program.file == doc.uri) {
        return SourceLocation(doc.uri, clash.program.line, clash.program.column);
    }
    return docCall;
}

std::string siteOf(const Document& doc, const SourceLocation& call) {
    const std::string& file = call.getFilename();
    return (file == doc.uri ? UriUtils::uriToFilePath(file) : file) + ":" + std::to_string(call.getLine());
}

} // namespace

void ImportResolver::mergeImplicitReflection(const Document& doc, bool astIsCurrent, MergeTarget& target,
                                             std::unordered_set<std::string>& visited, ImportSummary& summary) {
    const auto* program = programOf(doc);
    const auto docCall = program ? program->getFirstGetClassCall() : std::nullopt;
    const auto call = docCall ? docCall : importedGetClassCall(visited);
    if (!call && (astIsCurrent || !textCallsGetClass(doc.content))) return;

    // As for unresolved types, no error is better than a wrong one: a library
    // import or an unreadable file may provide the class.
    const bool certain = astIsCurrent && summary.complete;
    const auto reportClash = [&](const util::LibraryNameClash& clash) {
        const auto place = placeOfClash(doc, clash, docCall);
        if (!certain || !place || !call) return;
        util::LibraryNameClash shown = clash;
        if (shown.program.file == doc.uri) shown.program.file = UriUtils::uriToFilePath(doc.uri);
        summary.problems.push_back(problemAt(doc, *place, shown.message(siteOf(doc, *call)))
            .withSourceException("TypeException").build());
    };

    const std::string written = importedReflectionLibrary(visited);
    if (!written.empty()) {
        const auto clash = reflectionClash(doc, written, visited);
        if (clash && clash->twoLibraries) reportClash(*clash);
        return;
    }

    const std::string docPath = utils::normalizeImportPath(UriUtils::uriToFilePath(doc.uri));
    const auto search = librarySearch(docPath, visited);
    for (const auto& root : search.roots()) {
        const std::string classFile = utils::normalizeImportPath(root.classFile);
        const FileEntry* entry = loadEntry(classFile);
        if (!entry || !entry->reflectionLibrary) continue;
        if (const auto clash = reflectionClash(doc, classFile, visited)) {
            reportClash(*clash);  // merging would replace the user's class
        } else {
            summary.complete = mergeFile(classFile, target, visited) && summary.complete;
        }
        return;
    }

    if (!certain || !docCall || (projectConfig_ && projectConfig_->ignoredOutsidePaths())) return;
    const auto missing = util::missingReflectionLibrary(search, UriUtils::uriToFilePath(doc.uri));
    summary.problems.push_back(problemAt(doc, *docCall, missing.message)
        .withSourceException("ClassNotFoundException")
        .withData("missingName", constants::stdlib::reflect::CLASS)
        .withData("importFile", missing.importFile)
        .build());
}

// A @Proxyable interface of the document that gets a proxy class needs
// lib/reflect's Proxy.mt, as in the compiler's requireProxyLibrary.
void ImportResolver::reportMissingProxyLibrary(const Document& doc, const std::string& docPath,
                                               const std::unordered_set<std::string>& visited,
                                               ImportSummary& summary) const {
    namespace reflect = constants::stdlib::reflect;
    const auto* program = programOf(doc);
    if (!program || !summary.complete || summary.typeNames.count(reflect::INVOCATION_HANDLER) > 0
        || (projectConfig_ && projectConfig_->ignoredOutsidePaths())) {
        return;
    }
    const auto* iface = optimizer::passes::proxy::ProxyPolicy::firstProxied({program});
    if (!iface) return;
    const auto missing = util::missingProxyLibrary(librarySearch(docPath, visited), UriUtils::uriToFilePath(doc.uri));
    summary.problems.push_back(problemAt(doc, iface->getLocation(), missing.message)
        .withSourceException("ClassNotFoundException")  // offers the import
        .withData("missingName", reflect::PROXY)
        .withData("importFile", missing.importFile)
        .build());
}

std::optional<SourceLocation> ImportResolver::importedGetClassCall(
    const std::unordered_set<std::string>& visited) const {
    // By path, so the file named in an error does not change between parses.
    std::map<std::string, SourceLocation> calls;
    for (const auto& path : visited) {
        const auto it = cache_.find(path);
        if (it != cache_.end() && it->second.getClassCall) calls.emplace(path, *it->second.getClassCall);
    }
    if (calls.empty()) return std::nullopt;
    return calls.begin()->second;
}

std::string ImportResolver::importedReflectionLibrary(const std::unordered_set<std::string>& visited) const {
    std::string found;
    for (const auto& path : visited) {
        const auto it = cache_.find(path);
        if (it != cache_.end() && it->second.reflectionLibrary && (found.empty() || path < found)) found = path;
    }
    return found;
}

std::optional<util::LibraryNameClash> ImportResolver::reflectionClash(
    const Document& doc, const std::string& classFile, const std::unordered_set<std::string>& visited) {
    std::unordered_set<std::string> closure;
    collectClosure(classFile, closure);
    std::vector<util::DeclaredType> library;
    for (const auto& path : closure) {
        const auto& types = cache_.at(path).types;
        library.insert(library.end(), types.begin(), types.end());
    }

    std::vector<util::DeclaredType> own;
    if (const auto* program = programOf(doc)) own = ast::utils::declaredTypes(*program);
    std::vector<std::string> imported(visited.begin(), visited.end());
    std::sort(imported.begin(), imported.end());
    for (const auto& path : imported) {
        const auto it = cache_.find(path);
        if (it == cache_.end() || closure.count(path) > 0) continue;
        own.insert(own.end(), it->second.types.begin(), it->second.types.end());
    }
    return util::findLibraryClash(own, library);
}

void ImportResolver::collectClosure(const std::string& path, std::unordered_set<std::string>& closure) {
    if (closure.count(path) > 0) return;
    const FileEntry* entry = loadEntry(path);
    if (!entry) return;
    closure.insert(path);
    for (const auto& nested : entry->nestedImports) collectClosure(nested.path, closure);
}

util::StandardLibrarySearch ImportResolver::librarySearch(const std::string& docPath,
                                                          const std::unordered_set<std::string>& visited) const {
    util::StandardLibrarySearch search;
    for (const auto& path : visited) {
        if (path != docPath) search.usedFiles.push_back(path);
    }
    std::sort(search.usedFiles.begin(), search.usedFiles.end());
    search.locations = util::StandardLibraryLocations::current();
    if (!projectConfig_ || !projectConfig_->isLoaded()) return search;

    search.searchPaths = projectConfig_->getSearchPaths();
    const auto& aliases = projectConfig_->getAliases();
    for (const auto& [name, directory] : std::map<std::string, std::string>(aliases.begin(), aliases.end())) {
        search.aliasTargets.push_back(directory);
    }
    // A file outside the project is compiled without its import rules.
    search.projectRoot = projectConfig_->getProjectRoot();
    if (!search.mayImport(docPath)) search.projectRoot.clear();
    return search;
}

} // namespace mtype::lsp
