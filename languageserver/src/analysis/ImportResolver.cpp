#include "ImportResolver.hpp"
#include "BestEffortLexer.hpp"
#include "EnvironmentMerge.hpp"
#include "SymbolRegistrationVisitor.hpp"
#include "../utils/ImportPathResolver.hpp"
#include "../utils/MemoryFileReader.hpp"
#include "../utils/PathText.hpp"
#include "../utils/UriUtils.hpp"
#include "../imports/ImportStatements.hpp"
#include "../../../mType/lexer/Lexer.hpp"
#include "../../../mType/parser/Parser.hpp"
#include "../../../mType/services/ImportManager.hpp"
#include "../../../mType/environment/EnvironmentBuilder.hpp"
#include "../../../mType/ast/nodes/statements/ImportNode.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/InterfaceNode.hpp"
#include "../../../mType/ast/nodes/annotations/AnnotationDeclarationNode.hpp"
#include "../../../mType/ast/nodes/expressions/BoolNode.hpp"
#include "../../../mType/ast/nodes/expressions/FloatNode.hpp"
#include "../../../mType/ast/nodes/expressions/IntegerNode.hpp"
#include "../../../mType/ast/nodes/expressions/NullNode.hpp"
#include "../../../mType/ast/nodes/expressions/StringNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionNode.hpp"
#include "../../../mType/ast/nodes/statements/AssignmentNode.hpp"
#include "../../../mType/ast/utils/ReflectionDeclarations.hpp"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>

namespace fs = std::filesystem;

namespace mtype::lsp {

namespace {

using ImportSpec = ImportResolver::ImportSpec;

std::string normalizePath(const std::string& path) {
    return utils::normalizeImportPath(path);
}

bool readFile(const std::string& path, std::string& out) {
    std::ifstream file(PathText::toPath(path));
    if (!file.is_open()) return false;
    std::stringstream buffer;
    buffer << file.rdbuf();
    out = buffer.str();
    return true;
}

// Equal apart from `\r`: a text-mode read turns CRLF into LF, while an
// editor buffer keeps the file's CRLF.
bool sameText(const std::string& a, const std::string& b) {
    size_t i = 0;
    size_t j = 0;
    while (true) {
        while (i < a.size() && a[i] == '\r') ++i;
        while (j < b.size() && b[j] == '\r') ++j;
        if (i == a.size() || j == b.size()) {
            return i == a.size() && j == b.size();
        }
        if (a[i] != b[j]) return false;
        ++i;
        ++j;
    }
}

const ast::nodes::statements::ProgramNode* asProgram(const ast::ASTNode* node) {
    return dynamic_cast<const ast::nodes::statements::ProgramNode*>(node);
}

// The import statements of a parsed file.
std::vector<ImportSpec> collectImportSpecs(const ast::ASTNode* root) {
    std::vector<ImportSpec> specs;
    const auto* program = asProgram(root);
    if (!program) return specs;
    for (const auto& stmt : program->getStatements()) {
        const auto* importNode = dynamic_cast<const ast::nodes::statements::ImportNode*>(stmt.get());
        if (!importNode) continue;
        ImportSpec spec;
        spec.path = importNode->getFilePath();
        spec.library = importNode->isLibraryImport();
        spec.location = importNode->getLocation();
        spec.names = importNode->getImportedSymbols();
        // The compiler registers both the original and the alias.
        for (const auto& originalToAlias : importNode->getSymbolAliases()) {
            spec.names.push_back(originalToAlias.second);
        }
        specs.push_back(std::move(spec));
    }
    return specs;
}

// Fallback for a document whose current content doesn't parse. The tokens may
// stop at a lexer error, so callers treat the result as incomplete. (Those of
// `doc` are still the previous content's.)
std::vector<ImportSpec> typedImportSpecs(const Document& doc) {
    std::vector<ImportSpec> specs;
    const auto tokens = analysis::lexBestEffort(doc.uri, doc.content).tokens;
    for (auto& imported : imports::scanImportedPaths(tokens, doc.content)) {
        ImportSpec spec;
        spec.path = std::move(imported.path);
        specs.push_back(std::move(spec));
    }
    return specs;
}

bool isLiteral(const ast::ASTNode* node) {
    using namespace ast::nodes::expressions;
    return dynamic_cast<const IntegerNode*>(node) || dynamic_cast<const FloatNode*>(node)
        || dynamic_cast<const BoolNode*>(node) || dynamic_cast<const StringNode*>(node)
        || dynamic_cast<const NullNode*>(node);
}

// MYT-442 — the top-level names a file declares (what the compiler exports,
// ImportHelper::collectExportedSymbols, plus annotation types), and whether
// it is opaque: an `@Builder` class (its generated companion isn't in the
// source), or top-level code beyond declarations and literal globals.
void scanTopLevel(const ast::ASTNode* root, std::unordered_set<std::string>& names, bool& opaque) {
    using namespace ast::nodes;
    const auto* program = asProgram(root);
    if (!program) {
        opaque = true;
        return;
    }
    for (const auto& stmt : program->getStatements()) {
        const ast::ASTNode* node = stmt.get();
        if (const auto* cls = dynamic_cast<const classes::ClassNode*>(node)) {
            names.insert(cls->getClassName());
            if (cls->hasAnnotation("Builder")) opaque = true;
        } else if (const auto* iface = dynamic_cast<const classes::InterfaceNode*>(node)) {
            names.insert(iface->getName());
        } else if (const auto* fn = dynamic_cast<const functions::FunctionNode*>(node)) {
            names.insert(fn->getName());
        } else if (const auto* anno = dynamic_cast<const annotations::AnnotationDeclarationNode*>(node)) {
            names.insert(anno->getName());
        } else if (const auto* global = dynamic_cast<const statements::AssignmentNode*>(node)) {
            names.insert(global->getVariableName());
            if (!isLiteral(global->getValue())) opaque = true;
        } else if (!dynamic_cast<const statements::ImportNode*>(node)) {
            opaque = true;
        }
    }
}

void collectDeclaredTypeNames(const ast::ASTNode* root,
                              std::unordered_set<std::string>& out) {
    const auto* program = asProgram(root);
    if (!program) return;
    for (const auto& stmt : program->getStatements()) {
        if (const auto* cls = dynamic_cast<const ast::nodes::classes::ClassNode*>(stmt.get())) {
            out.insert(cls->getClassName());
        } else if (const auto* iface =
                       dynamic_cast<const ast::nodes::classes::InterfaceNode*>(stmt.get())) {
            out.insert(iface->getName());
        }
    }
}

} // namespace

ImportResolver::ImportResolver() {
}

void ImportResolver::setProjectConfig(std::shared_ptr<ProjectConfigProvider> config) {
    projectConfig_ = std::move(config);
    clearCache();
}

void ImportResolver::clearCache() {
    projects_.clear();
    project_ = nullptr;
}

void ImportResolver::invalidate(const std::string& filePath) {
    forget(normalizePath(filePath));
}

void ImportResolver::forget(const std::string& path) {
    for (auto& [projectFile, project] : projects_) project.entries.erase(path);
}

void ImportResolver::enterProjectOf(const std::string& filePath) {
    const auto rules = projectConfig_ ? projectConfig_->configFor(filePath) : noProject_;
    ProjectFiles& project = projects_[rules->getProjectFile()];
    if (project.rules != rules) project = ProjectFiles{rules, {}};  // new, or read again
    project_ = &project;
}

void ImportResolver::fileChangedOnDisk(const std::string& filePath, bool existenceChanged) {
    if (existenceChanged) {
        clearCache();
    } else {
        invalidate(filePath);
    }
}

bool ImportResolver::setOpenBuffer(const std::string& filePath, const std::string& content) {
    const std::string key = normalizePath(filePath);
    const auto open = openBuffers_.find(key);
    if (open != openBuffers_.end() && open->second == content) return false; // the cached parse still holds
    std::string before;
    const bool isOther = !readSource(key, before) || !sameText(before, content);
    openBuffers_.insert_or_assign(key, content);
    forget(key);
    return isOther;
}

bool ImportResolver::clearOpenBuffer(const std::string& filePath) {
    const std::string key = normalizePath(filePath);
    auto it = openBuffers_.find(key);
    if (it == openBuffers_.end()) {
        return false;
    }
    std::string disk;
    const bool unsaved = !readFile(key, disk) || !sameText(disk, it->second);
    openBuffers_.erase(it);
    if (unsaved) {
        forget(key);
    }
    return unsaved;
}

ImportSummary ImportResolver::resolveImports(Document* doc, bool astIsCurrent) {
    ImportSummary summary;
    if (!doc || !doc->environment) {
        return summary;
    }
    enterProjectOf(UriUtils::uriToFilePath(doc->uri));

    // After a failed parse the retained last-good AST still names the
    // imports after the error and the `import lib` ones, and the tokens add
    // what was typed since. Duplicates are harmless: `visited`
    // and `typeNames` are sets. Either way the list may be off, so the
    // summary is incomplete.
    bool complete = astIsCurrent && !doc->ast.empty();
    auto specs = doc->ast.empty() ? std::vector<ImportSpec>{}
                                  : collectImportSpecs(doc->ast.front().get());
    if (!complete) {
        auto typed = typedImportSpecs(*doc);
        specs.insert(specs.end(), std::make_move_iterator(typed.begin()),
                     std::make_move_iterator(typed.end()));
    }

    const std::string docPath = normalizePath(UriUtils::uriToFilePath(doc->uri));
    std::unordered_set<std::string> visited{docPath}; // never import self
    MergeTarget target{doc->environment, doc->symbolLocations, summary.typeNames};
    for (const auto& spec : specs) {
        // No short-circuit: keep merging what does resolve, for completion.
        complete = mergeImport(spec, docPath, target, visited) && complete;
    }
    summary.complete = complete;
    mergeImplicitReflection(*doc, astIsCurrent, target, visited, summary);
    if (astIsCurrent) {
        reportMissingProxyLibrary(*doc, docPath, visited, summary);
        reportDuplicateTypes(*doc, docPath, visited, summary);
        reportDuplicateFunctions(*doc, docPath, visited, summary);
        reportUnknownLibrary(*doc, docPath, summary);
        reportCircularImport(*doc, docPath, summary);
    }
    summary.files = std::move(visited);
    return summary;
}

bool ImportResolver::mergeImport(const ImportSpec& spec, const std::string& fromPath,
                                 MergeTarget& target, std::unordered_set<std::string>& visited) {
    target.typeNames.insert(spec.names.begin(), spec.names.end());
    if (spec.library) {
        return false; // native library: its types are invisible to the LS
    }
    const std::string path = resolveTarget(fromPath, spec.path);
    if (path.empty()) {
        return false;
    }
    return mergeFile(path, target, visited);
}

bool ImportResolver::mergeFile(const std::string& path, MergeTarget& target,
                               std::unordered_set<std::string>& visited) {
    bool complete = true;
    forEachImportedFile(path, visited, [&](const std::string&, const FileEntry* entry) {
        complete = entry && entry->selfComplete && complete;
        if (!entry) return true; // unreadable or unparsable: merge the others
        analysis::registerAll(*entry->env, *target.env);
        for (const auto& [name, location] : entry->locations) {
            target.locations[name] = location;
        }
        target.typeNames.insert(entry->typeNames.begin(), entry->typeNames.end());
        return true;
    });
    return complete;
}

const ImportResolver::FileEntry* ImportResolver::loadEntry(const std::string& path) {
    auto it = project_->entries.find(path);
    if (it != project_->entries.end()) {
        return &it->second;
    }
    // Failures aren't cached, so a broken import is retried once fixed.
    auto entry = parseEntry(path);
    if (!entry) {
        return nullptr;
    }
    return &project_->entries.emplace(path, std::move(*entry)).first->second;
}

bool ImportResolver::readSource(const std::string& path, std::string& out) const {
    auto it = openBuffers_.find(path);
    if (it != openBuffers_.end()) {
        out = it->second; // the editor's unsaved text wins over disk
        return true;
    }
    return readFile(path, out);
}

std::optional<ImportResolver::FileEntry> ImportResolver::parseEntry(const std::string& path) const {
    std::string content;
    if (!readSource(path, content)) {
        return std::nullopt;
    }
    try {
        auto fileReader = std::make_unique<MemoryFileReader>();
        fileReader->setContent(path, content);
        lexer::Lexer lexer(path, std::move(fileReader));
        parser::Parser parser(lexer, std::make_unique<services::ImportManager>(),
                              parser::ImportAliasMode::AsWritten);
        auto program = parser.parseProgram();
        if (!program) {
            return std::nullopt;
        }

        FileEntry entry;
        entry.env = environment::EnvironmentBuilder::createDefault();
        SymbolRegistrationVisitor visitor(entry.env);
        visitor.processProgram(program.get(), path);
        entry.locations = visitor.getSymbolLocations();
        collectDeclaredTypeNames(program.get(), entry.typeNames);
        scanTopLevel(program.get(), entry.declaredNames, entry.closureOpaque);
        if (const auto* parsed = asProgram(program.get())) {
            entry.getClassCall = parsed->getFirstGetClassCall();
            entry.reflectionLibrary = ast::utils::declaresReflectionClass(*parsed);
            entry.types = ast::utils::declaredTypes(*parsed);
            entry.functions = analysis::declaredFunctions(*parsed);
        }

        for (const auto& spec : collectImportSpecs(program.get())) {
            entry.typeNames.insert(spec.names.begin(), spec.names.end());
            entry.declaredNames.insert(spec.names.begin(), spec.names.end());
            const std::string nested = spec.library ? "" : resolveTarget(path, spec.path);
            if (nested.empty()) {
                entry.selfComplete = false;
            } else {
                entry.nestedImports.push_back({nested, spec.path, spec.location});
            }
        }
        return entry;
    } catch (const std::exception&) {
        return std::nullopt; // parse or registration error in the imported file
    }
}

std::optional<std::unordered_set<std::string>> ImportResolver::visibleNamesThrough(
    const std::string& fromFilePath, const std::string& importPath) {
    enterProjectOf(fromFilePath);
    const std::string path = resolveTarget(fromFilePath, importPath);
    if (path.empty()) {
        return std::nullopt;
    }
    std::unordered_set<std::string> names;
    std::unordered_set<std::string> visited{normalizePath(fromFilePath)};
    bool certain = true;
    forEachImportedFile(path, visited, [&](const std::string&, const FileEntry* entry) {
        certain = entry && entry->selfComplete && !entry->closureOpaque;
        if (certain) names.insert(entry->declaredNames.begin(), entry->declaredNames.end());
        return certain;
    });
    return certain ? std::optional(std::move(names)) : std::nullopt;
}

std::string ImportResolver::resolveTarget(const std::string& fromFilePath,
                                          const std::string& importPath) const {
    // Shared with the import-edit builder (MYT-441), so a quick fix finds the
    // statement that already imports a file the way resolution does.
    return utils::resolveImportFile(*project_->rules, fromFilePath, importPath);
}

} // namespace mtype::lsp
