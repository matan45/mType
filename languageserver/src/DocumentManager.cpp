#include "DocumentManager.hpp"
#include "../../mType/token/TokenType.hpp"
#include "../../mType/environment/EnvironmentBuilder.hpp"
#include "../../mType/environment/registry/ClassRegistry.hpp"
#include "../../mType/environment/registry/InterfaceRegistry.hpp"
#include "../../mType/environment/registry/InterfaceDefinition.hpp"
#include "../../mType/environment/registry/MethodDefinition.hpp"
#include "../../mType/ast/AccessModifier.hpp"
#include "../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../mType/diagnostics/DiagnosticBuilder.hpp"
#include "../../mType/diagnostics/ExceptionConverter.hpp"
#include "../../mType/diagnostics/ErrorCodeRegistry.hpp"
#include "../../mType/diagnostics/SourceFileCache.hpp"
#include "../../mType/analysis/OverrideAnnotationChecker.hpp"
#include "../../mType/analysis/UnusedVariableAnalyzer.hpp"
#include "../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../mType/types/TypeSubstitutionService.hpp"
#include "../../mType/types/TypeConversionUtils.hpp"
#include "../../mType/types/UnifiedType.hpp"
#include "utils/MemoryFileReader.hpp"
#include "analysis/SymbolRegistrationVisitor.hpp"
#include "../../mType/optimizer/passes/LombokSynthesisPass.hpp"
#include "../../mType/optimizer/base/OptimizationContext.hpp"
#include "../../mType/optimizer/OptimizationConfig.hpp"
#include "analysis/ImportResolver.hpp"
#include "analysis/InheritanceAnalyzer.hpp"
#include "analysis/UnresolvedTypeAnalyzer.hpp"
#include "analysis/BoundAnalyzer.hpp"
#include "analysis/CallAnalyzer.hpp"
#include "analysis/DefiniteAssignmentAnalyzer.hpp"
#include "analysis/DuplicateCaseAnalyzer.hpp"
#include "analysis/UnknownFieldAnalyzer.hpp"
#include "analysis/OperandAnalyzer.hpp"
#include "analysis/BestEffortLexer.hpp"
#include "analysis/ReceiverTypeResolver.hpp"
#include "analysis/InterfaceConformance.hpp"
#include "analysis/TypeHierarchy.hpp"
#include "analysis/MemberAtCursor.hpp"
#include "analysis/MemberHoverText.hpp"
#include "analysis/SignatureLabel.hpp"
#include "utils/ProjectConfigProvider.hpp"
#include "utils/UriUtils.hpp"
#include <sstream>
#include <algorithm>
#include <regex>
#include <unordered_set>

using namespace lexer;
using namespace token;
using namespace parser;
using namespace environment;
using namespace services;

namespace mtype::lsp {

namespace {

// MYT-361/594 — one MissingInterfaceMethod diagnostic per required signature
// (the whole interface closure, substituted) that neither the class nor one of
// its ancestor classes provides.
void appendMissingInterfaceMethods(
    const ast::nodes::classes::ClassNode& classNode,
    const runtimeTypes::klass::ClassDefinition& classDef,
    const std::shared_ptr<runtimeTypes::klass::InterfaceRegistry>& interfaceRegistry,
    const analysis::TypeHierarchy& hierarchy,
    const ::types::TypeSubstitutionService& subst,
    std::vector<diagnostics::Diagnostic>& out)
{
    std::vector<runtimeTypes::klass::MethodSignature> required;
    std::unordered_set<std::string> emitted;
    for (const auto& interfaceName : classNode.getImplementedInterfaces()) {
        analysis::collectInterfaceSignatures(interfaceName, interfaceRegistry,
            required, emitted, subst);
    }

    for (const auto& sig : required) {
        const bool provided = analysis::classChainProvides(hierarchy, classDef, sig.name,
            [&sig](const runtimeTypes::klass::MethodDefinition& candidate,
                   const analysis::TypeArgMap& ownerArgs) {
                return analysis::overloadMatchesSignature(candidate, sig, ownerArgs);
            });
        if (provided) continue;

        out.push_back(
            diagnostics::DiagnosticBuilder(diagnostics::codes::InheritanceError)
                .withMessage("class '" + classNode.getClassName()
                    + "' must implement interface method '" + sig.name + "'")
                .withPrimary(classNode.getLocation(), "missing interface method")
                .withSourceException("MissingInterfaceMethod")
                .build());
    }
}

std::vector<diagnostics::Diagnostic> findMissingInterfaceMethodDiagnostics(const Document& doc)
{
    std::vector<diagnostics::Diagnostic> out;
    if (!doc.environment) return out;

    auto classRegistry = doc.environment->getClassRegistry();
    auto interfaceRegistry = doc.environment->getInterfaceRegistry();
    if (!classRegistry || !interfaceRegistry) return out;

    ::types::TypeSubstitutionService subst;
    // MYT-594 — walks parents by name; the LSP never links them.
    const analysis::TypeHierarchy hierarchy(*doc.environment);

    for (const auto& root : doc.ast) {
        auto* program = dynamic_cast<ast::nodes::statements::ProgramNode*>(root.get());
        if (!program) continue;

        for (const auto& statement : program->getStatements()) {
            auto* classNode = dynamic_cast<ast::nodes::classes::ClassNode*>(statement.get());
            if (!classNode || classNode->getImplementedInterfaces().empty()) continue;

            auto classDef = classRegistry->findClass(classNode->getClassName());
            if (!classDef) continue;

            appendMissingInterfaceMethods(*classNode, *classDef, interfaceRegistry,
                hierarchy, subst, out);
        }
    }

    return out;
}

std::optional<DocumentManager::SymbolLocation> lookupSymbolLocation(
    const Document& doc, const std::string& key)
{
    auto it = doc.symbolLocations.find(key);
    if (it == doc.symbolLocations.end()) return std::nullopt;
    DocumentManager::SymbolLocation result;
    result.uri = it->second.uri;
    result.line = it->second.line;
    result.column = it->second.column;
    return result;
}

} // namespace

DocumentManager::DocumentManager() {
    // ImportManager is now per-document for LSP
    importResolver_ = std::make_unique<ImportResolver>();
}

DocumentManager::~DocumentManager() = default;

void DocumentManager::setProjectConfig(std::shared_ptr<ProjectConfigProvider> config) {
    if (importResolver_) {
        importResolver_->setProjectConfig(std::move(config));
    }
}

void DocumentManager::openDocument(const std::string& uri, const std::string& content, int version) {
    // From their next parse on, documents importing this file read this
    // text instead of the disk version (MYT-426).
    importResolver_->setOpenBuffer(UriUtils::uriToFilePath(uri), content);
    addDocument(uri, content, version, /*diskSnapshot*/ false);
}

void DocumentManager::openDiskSnapshot(const std::string& uri, const std::string& content) {
    addDocument(uri, content, 1, /*diskSnapshot*/ true);
}

void DocumentManager::addDocument(const std::string& uri, const std::string& content, int version,
                                  bool diskSnapshot) {
    auto doc = std::make_unique<Document>();
    doc->uri = uri;
    doc->content = content;
    doc->version = version;
    doc->diskSnapshot = diskSnapshot;

    documents_[uri] = std::move(doc);
    parseDocument(uri);
}

UpdateResult DocumentManager::updateDocument(const std::string& uri, const std::string& content, int version) {
    auto it = documents_.find(uri);
    if (it == documents_.end()) return UpdateResult::NotOpen;
    if (version <= it->second->version) return UpdateResult::Stale;
    if (!it->second->diskSnapshot) {
        importResolver_->setOpenBuffer(UriUtils::uriToFilePath(uri), content);
    }
    it->second->content = content;
    it->second->version = version;
    it->second->isParsed = false;
    it->second->lastParseSucceeded = false;
    parseDocument(uri);
    return UpdateResult::Applied;
}

void DocumentManager::clearImportCache() {
    if (importResolver_) {
        importResolver_->clearCache();
    }
}

void DocumentManager::importFileChanged(const std::string& uri, bool existenceChanged) {
    importResolver_->fileChangedOnDisk(UriUtils::uriToFilePath(uri), existenceChanged);
}

bool DocumentManager::closeDocument(const std::string& uri) {
    // Drop the file's cached source so a stale snippet can't show up if
    // the same URI is reopened with different content.
    diagnostics::SourceFileCache::instance().invalidate(uri);
    auto it = documents_.find(uri);
    if (it == documents_.end()) return false;
    const bool editorBuffer = !it->second->diskSnapshot;
    documents_.erase(it);
    // Imports go back to disk; report whether importers saw unsaved text.
    return editorBuffer && importResolver_->clearOpenBuffer(UriUtils::uriToFilePath(uri));
}

Document* DocumentManager::getDocument(const std::string& uri) {
    auto it = documents_.find(uri);
    return it != documents_.end() ? it->second.get() : nullptr;
}

const Document* DocumentManager::getDocument(const std::string& uri) const {
    auto it = documents_.find(uri);
    return it != documents_.end() ? it->second.get() : nullptr;
}

std::vector<std::string> DocumentManager::getAllOpenUris() const {
    std::vector<std::string> uris;
    uris.reserve(documents_.size());
    for (const auto& [uri, _] : documents_) {
        uris.push_back(uri);
    }
    return uris;
}

void DocumentManager::parseDocument(const std::string& uri) {
    auto doc = getDocument(uri);
    if (!doc) {
        return;
    }

    // Publish the in-memory editor buffer to the diagnostic source cache
    // BEFORE parsing, so any throw from the parser/lexer can resolve its
    // span back to the unsaved content the user is currently editing.
    // The Lexer constructor also publishes (from disk-on-load), but the
    // LSP needs the buffer-truth so unsaved changes show in snippets.
    diagnostics::SourceFileCache::instance().publishFromContent(
        uri, doc->content);

    try {
        // Clear diagnostics but preserve AST and environment if parse fails
        doc->diagnostics.clear();
        doc->tokens.clear();
        doc->tokenOffsets.reset();

        // Save previous AST and environment in case parse fails
        std::vector<std::unique_ptr<ast::ASTNode>> previousAst;
        std::shared_ptr<environment::Environment> previousEnvironment;
        std::unordered_map<std::string, SymbolLocationInfo> previousSymbolLocations;

        if (!doc->ast.empty()) {
            // Keep a backup of the previous valid state
            // We can't move, so we'll just keep the old one if parsing fails
        }

        // Create an in-memory file reader for LSP
        auto fileReader = std::make_unique<MemoryFileReader>();
        fileReader->setContent(uri, doc->content);

        // The parser holds a reference to the lexer: drop it first, so a
        // failed construction below can't leave it bound to a dead lexer.
        doc->parser.reset();
        doc->lexer = std::make_unique<Lexer>(uri, std::move(fileReader));

        // Try to parse the document to get new AST
        std::vector<std::unique_ptr<ast::ASTNode>> newAst;
        bool parseSucceeded = false;

        try {
            // Inside the try (MYT-535): the parser lexes its first token on
            // construction, so a lexer error there is a failed parse too.
            // It takes ownership of a per-document ImportManager.
            doc->parser = std::make_unique<Parser>(*doc->lexer, std::make_unique<ImportManager>(),
                                                   parser::ImportAliasMode::AsWritten);
            auto program = doc->parser->parseProgram();
            if (program) {
                newAst.push_back(std::move(program));
                parseSucceeded = true;
            }
        } catch (const std::exception& e) {
            doc->diagnostics.push_back(diagnostics::fromException(e));
        }

        // Only a successful parse replaces the AST; a failed one keeps the
        // last good AST. The environment is always fresh (MYT-426): a failed
        // parse re-registers the last good AST below, so the imports merged
        // afterwards replace stale definitions instead of piling up on them.
        if (parseSucceeded && !newAst.empty()) {
            doc->ast = std::move(newAst);
        }
        doc->environment = EnvironmentBuilder::createDefault();
        doc->symbolLocations.clear();
        doc->parseGeneration = ++parseCount_;

        // Build symbol tables from AST using symbol registration
        bool registrationOk = false;
        try {
            if (parseSucceeded && !doc->ast.empty()) {
                // Run Lombok synthesis on the parsed AST FIRST so the members it
                // generates (@Getter/@Setter accessors, constructors, toString,
                // and @Builder companion classes) are visible to completion,
                // hover, and go-to-definition. The compiler runs this same pass
                // in the optimizer pipeline; the LSP doesn't execute the full
                // optimizer, so we invoke just this pass directly here. It
                // mutates each ProgramNode in place (and appends builder
                // classes), exactly what the symbol-registration walk below
                // consumes. A failed parse's retained AST already went
                // through it, so it runs on a new AST only.
                optimizer::OptimizationConfig lombokCfg;
                lombokCfg.setPositionGeneratedCode(false);  // no place marks a node as generated here
                optimizer::base::OptimizationContext lombokCtx(doc->environment, lombokCfg);
                optimizer::passes::LombokSynthesisPass lombokPass;
                for (auto& node : doc->ast) {
                    if (node) node = lombokPass.optimize(std::move(node), lombokCtx);
                }
            }

            // Register all symbols (and their locations, for go-to-definition)
            // from the new AST, or from the last good one after a failed parse.
            doc->symbolLocations =
                SymbolRegistrationVisitor::registerPrograms(doc->ast, uri, doc->environment);
            registrationOk = parseSucceeded && !doc->ast.empty();
        } catch (const std::exception& e) {
            // The last good AST's registration errors were reported by its own parse.
            if (parseSucceeded) {
                doc->diagnostics.push_back(diagnostics::fromException(e));
            }
        }

        // MYT-756 — nobody sees the diagnostics of a copy read for a search,
        // and these checks take most of its time.
        const bool isReported = !doc->diskSnapshot;

        // MYT-50 LSP parity — run the missing-@Override checker against
        // every class registered in the document's environment. The check
        // is read-only and pure, identical to what ClassRegistrar runs on
        // the bytecode-compile path. Catches the case where a method
        // shadows a parent without `@Override` and surfaces an MT-W2002
        // warning in VS Code.
        if (isReported && doc->environment) {
            if (auto classRegistry = doc->environment->getClassRegistry()) {
                for (const auto& className : classRegistry->getAllItemNames()) {
                    auto cls = classRegistry->findClass(className);
                    if (!cls) continue;
                    auto warns = ::analysis::OverrideAnnotationChecker::check(*cls);
                    for (auto& w : warns) {
                        doc->diagnostics.push_back(std::move(w));
                    }
                }
            }
        }

        // MYT-49 — run the unused-variable analyzer. Conservative walker
        // (gives up on unfamiliar AST shapes so we never produce a false
        // positive) emits one MT-W2001 per declared-but-never-read local
        // with rename + remove fixes attached.
        if (isReported && parseSucceeded && !doc->ast.empty()) {
            auto unusedWarnings = ::analysis::UnusedVariableAnalyzer::analyze(
                doc->ast.front().get());
            for (auto& w : unusedWarnings) {
                doc->diagnostics.push_back(std::move(w));
            }
        }

        // Resolve and parse imported files (transitively) to get their
        // symbols. The summary records whether every import resolved.
        doc->importSummary = ImportSummary{};
        if (doc->environment && importResolver_) {
            try {
                doc->importSummary = importResolver_->resolveImports(doc, parseSucceeded);
                for (const auto& problem : doc->importSummary.problems) {
                    doc->diagnostics.push_back(problem);
                }
            } catch (const std::exception&) {
                // Silently ignore import resolution errors
            }
        }

        if (isReported && parseSucceeded && !doc->ast.empty() && doc->environment) {
            auto missingInterfaceDiagnostics =
                findMissingInterfaceMethodDiagnostics(*doc);
            for (auto& d : missingInterfaceDiagnostics) {
                doc->diagnostics.push_back(std::move(d));
            }
        }

        // Tokenize for token-based features. MYT-535: a lexer error keeps the
        // tokens before it and leaves the last good AST in place, as a parser
        // error does. The parse usually met the same error and reported it;
        // it doesn't when it stopped first (an earlier parser error) or a
        // speculative peek swallowed it.
        auto lexed = analysis::lexBestEffort(uri, doc->content);
        doc->tokens = std::move(lexed.tokens);
        doc->tokenOffsets.emplace(doc->content);
        if (lexed.error) {
            analysis::appendUnlessReported(doc->diagnostics, std::move(*lexed.error));
        }

        // MYT-440 — unresolved-type diagnostics. Only for a clean parse whose
        // imports all resolved: otherwise a type might come from a file the
        // LS couldn't read, and a false squiggle is worse than none. It
        // places them by token, so it needs every token (MYT-535).
        if (isReported && parseSucceeded && registrationOk && doc->importSummary.complete
            && doc->tokensCoverContent()) {
            for (auto& d : UnresolvedTypeAnalyzer::analyze(*doc)) {
                doc->diagnostics.push_back(std::move(d));
            }
            // MYT-731 — type arguments that do not satisfy their bounds.
            for (auto& d : BoundAnalyzer::analyze(*doc)) {
                doc->diagnostics.push_back(std::move(d));
            }
            // MYT-735 — variables read before they are assigned.
            for (auto& d : DefiniteAssignmentAnalyzer::analyze(*doc)) {
                doc->diagnostics.push_back(std::move(d));
            }
            for (auto& d : UnknownFieldAnalyzer::analyze(*doc)) {
                doc->diagnostics.push_back(std::move(d));
            }
            // MYT-756 — operands and case labels of a wrong type.
            for (auto& d : OperandAnalyzer::analyze(*doc)) {
                doc->diagnostics.push_back(std::move(d));
            }
            // MYT-751, 752 — constructors that may not be called, this(...) in a
            // circle, type arguments that nothing says.
            for (auto& d : CallAnalyzer::analyze(*doc)) {
                doc->diagnostics.push_back(std::move(d));
            }
            // MYT-742 — abstract methods left out, hierarchies too deep.
            for (auto& d : InheritanceAnalyzer::analyze(*doc)) {
                doc->diagnostics.push_back(std::move(d));
            }
        }

        if (isReported && parseSucceeded) {
            for (auto& d : DuplicateCaseAnalyzer::analyze(*doc)) {
                doc->diagnostics.push_back(std::move(d));
            }
        }

        doc->isParsed = true;
        doc->lastParseSucceeded = parseSucceeded;
        doc->registrationSucceeded = registrationOk;

    } catch (const std::exception& e) {
        doc->diagnostics.push_back(diagnostics::fromException(e));
        doc->isParsed = false;
        doc->lastParseSucceeded = false;
        doc->registrationSucceeded = false;
    }
}

std::string DocumentManager::getWordAtPosition(const std::string& uri, int line, int character) const {
    auto doc = getDocument(uri);
    if (!doc) return "";

    return extractWordAtPosition(doc->content, line, character);
}

std::string DocumentManager::extractWordAtPosition(const std::string& content, int line, int character) const {
    std::istringstream stream(content);
    std::string currentLine;
    int currentLineNum = 0;

    // Find the line
    while (std::getline(stream, currentLine) && currentLineNum < line) {
        currentLineNum++;
    }

    if (currentLineNum != line || character >= static_cast<int>(currentLine.length())) {
        return "";
    }

    // Find word boundaries
    int start = character;
    int end = character;

    // Move start backward
    while (start > 0 && (std::isalnum(currentLine[start - 1]) || currentLine[start - 1] == '_')) {
        start--;
    }

    // Move end forward
    while (end < static_cast<int>(currentLine.length()) &&
           (std::isalnum(currentLine[end]) || currentLine[end] == '_')) {
        end++;
    }

    return currentLine.substr(start, end - start);
}

std::vector<std::string> DocumentManager::getIdentifiersInScope(const std::string& uri, int line) const {
    auto doc = getDocument(uri);
    if (!doc) {
        return {};
    }

    std::vector<std::string> identifiers;

    // Extract variable declarations using regex patterns
    // Pattern matches: TypeName variableName = ...
    std::regex varDeclPattern("([A-Z][a-zA-Z0-9_]*(?:<[^>]+>)?)\\s+([a-z][a-zA-Z0-9_]*)\\s*=");

    std::istringstream stream(doc->content);
    std::string currentLine;
    int currentLineNum = 0;

    while (std::getline(stream, currentLine) && currentLineNum <= line) {
        std::smatch match;
        std::string::const_iterator searchStart(currentLine.cbegin());

        while (std::regex_search(searchStart, currentLine.cend(), match, varDeclPattern)) {
            std::string varName = match[2].str();
            // Avoid duplicates
            if (std::find(identifiers.begin(), identifiers.end(), varName) == identifiers.end()) {
                identifiers.push_back(varName);
            }
            searchStart = match.suffix().first;
        }

        currentLineNum++;
    }

    // If we have an environment, also add variables from variable manager
    if (doc->isParsed && doc->environment && doc->environment->getVariableManager()) {
        auto vars = doc->environment->getVariableManager()->getAllVariableNames();
        for (const auto& var : vars) {
            if (std::find(identifiers.begin(), identifiers.end(), var) == identifiers.end()) {
                identifiers.push_back(var);
            }
        }
    }

    return identifiers;
}

std::optional<DocumentManager::SymbolLocation> DocumentManager::findDefinition(
    const std::string& uri, int line, int character) const {

    auto doc = getDocument(uri);
    if (!doc || !doc->isParsed || !doc->environment) {
        return std::nullopt;
    }

    // Get the current line to check for method calls
    std::istringstream stream(doc->content);
    std::string currentLine;
    int currentLineNum = 0;
    while (std::getline(stream, currentLine) && currentLineNum < line) {
        currentLineNum++;
    }

    // Get the symbol name at the position
    std::string symbolName = extractWordAtPosition(doc->content, line, character);
    if (symbolName.empty()) {
        return std::nullopt;
    }

    // Check if this is a static member access (e.g., "ClassName::methodName(...)")
    // Look backwards from the character position to see if there's ::
    if (character > 1 && currentLineNum == line) {
        int colonPos = -1;

        // Look backwards through the current identifier and any whitespace to find ::
        for (int i = character - 1; i >= 1; i--) {
            if (currentLine[i] == ':' && currentLine[i - 1] == ':') {
                colonPos = i - 1; // Position of the first colon
                break;
            } else if (!std::isalnum(currentLine[i]) && currentLine[i] != '_' && !std::isspace(currentLine[i])) {
                // Found a character that's not part of an identifier, whitespace, or colon
                break;
            }
        }

        if (colonPos != -1) {
            // This is a static member access: extract the class name before ::
            int classStart = colonPos - 1;
            while (classStart >= 0 && (std::isalnum(currentLine[classStart]) || currentLine[classStart] == '_')) {
                classStart--;
            }
            classStart++;

            std::string className = currentLine.substr(classStart, colonPos - classStart);

            if (!className.empty()) {
                // Look for ClassName.memberName in symbol locations (static members use same format)
                if (auto result = lookupSymbolLocation(*doc, className + "." + symbolName)) {
                    return result;
                }
            }
        }
    }

    // MYT-359 / MYT-425 / MYT-496 — `obj.m()`, `obj.f`, `super.m()`; MYT-497 —
    // `obj.f = v`, `super.f`, a bare field inside a method. The
    // receiver is typed through the AST (chains like `getFoo().play()`,
    // `arr[0].play()`, `(c ? a : b).play()` included), then the member's
    // DECLARING type is found through the hierarchy: symbolLocations are keyed
    // "Owner.member", so inherited and extended-interface members land on
    // their declaration, imported ones too (ImportResolver merges locations).
    // A known owner without a location (implicit Object / Array members) and
    // an unresolved `super` stop here rather than jump to a same-named symbol.
    if (auto target = analysis::memberAtCursor(doc->environment, doc->ast, doc->tokens, line, character, symbolName)) {
        const std::string owner =
            analysis::declaringOwner(analysis::TypeHierarchy(*doc->environment), *target);
        if (!owner.empty()) return lookupSymbolLocation(*doc, owner + "." + symbolName);
        if (target->fromSuper) return std::nullopt;
        const std::string receiver = analysis::TypeHierarchy::baseName(target->receiverType);
        if (auto result = lookupSymbolLocation(*doc, receiver + "." + symbolName)) return result;
    }

    // Fall back to looking up the symbol directly (for classes, interfaces, functions)
    return lookupSymbolLocation(*doc, symbolName);
}

DocumentManager::CallContext DocumentManager::classifyCallContext(
    const std::string& content, int line, int character) const {
    CallContext ctx;

    std::istringstream stream(content);
    std::string currentLine;
    int currentLineNum = 0;
    while (std::getline(stream, currentLine) && currentLineNum < line) {
        currentLineNum++;
    }
    if (currentLineNum != line) return ctx;

    int lineLen = static_cast<int>(currentLine.length());
    if (character < 0 || character > lineLen) return ctx;

    // Walk left to the start of the hovered word.
    int wordStart = character;
    while (wordStart > 0
           && (std::isalnum(static_cast<unsigned char>(currentLine[wordStart - 1]))
               || currentLine[wordStart - 1] == '_')) {
        wordStart--;
    }

    // Skip whitespace before the word.
    int i = wordStart - 1;
    while (i >= 0 && std::isspace(static_cast<unsigned char>(currentLine[i]))) i--;
    if (i < 0) return ctx;

    // `::` lookbehind -> StaticMethod
    if (i >= 1 && currentLine[i] == ':' && currentLine[i - 1] == ':') {
        int idEnd = i - 2;
        while (idEnd >= 0 && std::isspace(static_cast<unsigned char>(currentLine[idEnd]))) idEnd--;
        int idStart = idEnd;
        while (idStart >= 0
               && (std::isalnum(static_cast<unsigned char>(currentLine[idStart]))
                   || currentLine[idStart] == '_')) {
            idStart--;
        }
        if (idEnd > idStart) {
            ctx.kind = CallContext::Kind::StaticMethod;
            ctx.receiver = currentLine.substr(idStart + 1, idEnd - idStart);
        }
        return ctx;
    }

    // `.` lookbehind -> Method
    if (currentLine[i] == '.') {
        int idEnd = i - 1;
        while (idEnd >= 0 && std::isspace(static_cast<unsigned char>(currentLine[idEnd]))) idEnd--;
        // Safe navigation (`obj?.method(`): the operator is `?.`, so step over
        // the `?` to reach the receiver identifier.
        if (idEnd >= 0 && currentLine[idEnd] == '?') {
            idEnd--;
            while (idEnd >= 0 && std::isspace(static_cast<unsigned char>(currentLine[idEnd]))) idEnd--;
        }
        int idStart = idEnd;
        while (idStart >= 0
               && (std::isalnum(static_cast<unsigned char>(currentLine[idStart]))
                   || currentLine[idStart] == '_')) {
            idStart--;
        }
        if (idEnd > idStart) {
            ctx.kind = CallContext::Kind::Method;
            ctx.receiver = currentLine.substr(idStart + 1, idEnd - idStart);

            // Check whether the receiver itself is preceded by `Class::` —
            // i.e. the chain is `Class::field.method(...)`. Capture the class
            // so the Method branch can resolve the static field's type.
            int j = idStart;
            while (j >= 0 && std::isspace(static_cast<unsigned char>(currentLine[j]))) j--;
            if (j >= 1 && currentLine[j] == ':' && currentLine[j - 1] == ':') {
                int cEnd = j - 2;
                while (cEnd >= 0 && std::isspace(static_cast<unsigned char>(currentLine[cEnd]))) cEnd--;
                int cStart = cEnd;
                while (cStart >= 0
                       && (std::isalnum(static_cast<unsigned char>(currentLine[cStart]))
                           || currentLine[cStart] == '_')) {
                    cStart--;
                }
                if (cEnd > cStart) {
                    ctx.receiverClass = currentLine.substr(cStart + 1, cEnd - cStart);
                }
            }
        }
        return ctx;
    }

    // Preceding identifier -> check for `new` keyword
    int idEnd = i;
    int idStart = idEnd;
    while (idStart >= 0
           && (std::isalnum(static_cast<unsigned char>(currentLine[idStart]))
               || currentLine[idStart] == '_')) {
        idStart--;
    }
    if (idEnd > idStart) {
        std::string prev = currentLine.substr(idStart + 1, idEnd - idStart);
        if (prev == "new") {
            ctx.kind = CallContext::Kind::Constructor;
        }
    }
    return ctx;
}

// MYT-359 / MYT-425 / MYT-496 — member hover. The AST path types the
// receiver even where classifyCallContext's text walk can't (`getFoo().play()`,
// `arr[0].play()`, `(c ? a : b).play()`) and keeps the receiver's generic
// arguments, so the hover shows substituted types. The text context is the
// fallback for parse-recovery cases without an AST node (upper-case `Foo.x`)
// and for `Class::x`, which parses as one VariableNode. nullopt: not a member
// site, keep looking; "": a `super.m()` that resolves to nothing — stop
// rather than show a same-named free function.
std::optional<std::string> DocumentManager::memberHoverAt(
    const Document& doc, const CallContext& ctx, int line, int character,
    const std::string& symbolName) const {
    const analysis::TypeHierarchy hierarchy(*doc.environment);
    if (auto target = analysis::memberAtCursor(doc.environment, doc.ast, doc.tokens, line, character, symbolName)) {
        std::string text = analysis::memberHover(hierarchy, *target);
        if (!text.empty() || target->fromSuper) return text;
    }
    const bool isStatic = ctx.kind == CallContext::Kind::StaticMethod;
    const bool upperReceiver = ctx.kind == CallContext::Kind::Method && !ctx.receiver.empty()
        && std::isupper(static_cast<unsigned char>(ctx.receiver.front()));
    if ((isStatic && !ctx.receiver.empty()) || upperReceiver) {
        analysis::MemberTarget target;
        target.receiverType = ctx.receiver;
        target.name = symbolName;
        target.isStatic = isStatic;
        std::string text = analysis::memberHover(hierarchy, target);
        if (!text.empty()) return text;
    }
    return std::nullopt;
}

std::string DocumentManager::formatClassHover(
    const runtimeTypes::klass::ClassDefinition& cls) const {
    std::string out = "class " + cls.getName();

    const auto& generics = cls.getGenericParameters();
    if (!generics.empty()) {
        out += "<";
        for (size_t i = 0; i < generics.size(); ++i) {
            if (i > 0) out += ", ";
            out += generics[i].name;
        }
        out += ">";
    }

    if (cls.hasParentClass()) {
        out += " extends " + cls.getParentClassName();
    }

    const auto& interfaces = cls.getImplementedInterfaces();
    if (!interfaces.empty()) {
        out += " implements ";
        for (size_t i = 0; i < interfaces.size(); ++i) {
            if (i > 0) out += ", ";
            out += interfaces[i];
        }
    }

    // Fields in declaration order.
    const auto& fieldOrder = cls.getInstanceFieldOrder();
    const auto& instanceFields = cls.getInstanceFields();
    for (const auto& fieldName : fieldOrder) {
        auto it = instanceFields.find(fieldName);
        if (it == instanceFields.end() || !it->second) continue;
        const auto& f = *it->second;
        out += "\n    " + f.getName() + ": " + analysis::renderValueTypeName(f.getType(), "");
    }

    // Constructors.
    for (const auto& ctor : cls.getConstructors()) {
        if (!ctor) continue;
        out += "\n    " + analysis::constructorSignatureLabel(cls.getName(), *ctor).text;
    }

    // Method signatures in declaration order; hide compiler-synthesized ones
    // (auto hashCode / equals etc., per ClassDefinition.hpp:40-48). Hard-cap
    // at 10 lines and append `... (N more)` when truncated.
    constexpr size_t METHOD_CAP = 10;
    const auto& methodOrder = cls.getInstanceMethodOrder();
    const auto& instanceMethods = cls.getInstanceMethods();
    std::vector<std::string> methodLines;
    for (const auto& mname : methodOrder) {
        auto it = instanceMethods.find(mname);
        if (it == instanceMethods.end()) continue;
        for (const auto& m : it->second) {
            if (!m || m->isSynthetic()) continue;
            methodLines.push_back(analysis::formatMethodHover(analysis::makeMethodHit(cls.getName(), m, {})));
        }
    }
    for (size_t i = 0; i < methodLines.size(); ++i) {
        if (i >= METHOD_CAP) {
            out += "\n    ... (" + std::to_string(methodLines.size() - METHOD_CAP) + " more)";
            break;
        }
        out += "\n    " + methodLines[i];
    }

    return out;
}

std::string DocumentManager::formatInterfaceHover(
    const runtimeTypes::klass::InterfaceDefinition& iface) const {
    std::string out = "interface " + iface.getName();

    const auto& generics = iface.getGenericParameters();
    if (!generics.empty()) {
        out += "<";
        for (size_t i = 0; i < generics.size(); ++i) {
            if (i > 0) out += ", ";
            out += generics[i].name;
        }
        out += ">";
    }

    const auto& exts = iface.getExtendedInterfaces();
    if (!exts.empty()) {
        out += " extends ";
        for (size_t i = 0; i < exts.size(); ++i) {
            if (i > 0) out += ", ";
            out += exts[i];
        }
    }

    for (const auto& sig : iface.getMethodSignatures()) {
        out += "\n    " + sig.name + "(";
        for (size_t i = 0; i < sig.parameters.size(); ++i) {
            if (i > 0) out += ", ";
            const auto& [pname, ptype] = sig.parameters[i];
            std::string typeStr = ptype ? ptype->toString() : std::string("?");
            out += typeStr + " " + pname;
        }
        out += ")";
        if (sig.returnType) {
            out += " : " + sig.returnType->toString();
        }
    }
    return out;
}

std::optional<std::string> DocumentManager::getTypeInfo(
    const std::string& uri, int line, int character) const {

    auto doc = getDocument(uri);
    if (!doc || !doc->isParsed || !doc->environment) {
        return std::nullopt;
    }

    // Get the symbol name at the position
    std::string symbolName = extractWordAtPosition(doc->content, line, character);
    if (symbolName.empty()) {
        return std::nullopt;
    }

    // Try to get type information from environment
    try {
        // Check for variables (unchanged from pre-MYT-357 behavior)
        auto varDef = doc->environment->findVariable(symbolName);
        if (varDef) {
            return symbolName + ": "
                + analysis::renderValueTypeName(varDef->getType(), varDef->getClassName());
        }

        // Classify call site once so each branch can route precisely.
        CallContext ctx = classifyCallContext(doc->content, line, character);
        auto classReg = doc->environment->getClassRegistry();
        auto funcReg = doc->environment->getFunctionRegistry();

        // `new Foo(...)` — list every constructor of Foo. Fall through to the
        // bare class lookup below when Foo has no explicit constructors.
        if (ctx.kind == CallContext::Kind::Constructor && classReg) {
            auto cls = classReg->findClass(symbolName);
            if (cls && !cls->getConstructors().empty()) {
                std::string out;
                for (const auto& ctor : cls->getConstructors()) {
                    if (!ctor) continue;
                    if (!out.empty()) out += "\n";
                    out += analysis::constructorSignatureLabel(symbolName, *ctor).text;
                }
                if (!out.empty()) return out;
            }
        }

        // `obj.m()`, `obj.f`, `super.m()`, `Class::m` / `Class::f`.
        if (classReg) {
            if (auto member = memberHoverAt(*doc, ctx, line, character, symbolName)) {
                if (member->empty()) return std::nullopt;
                return member;
            }
        }

        // Bare function — list every overload registered under this name.
        if (funcReg) {
            auto overloads = funcReg->getAllFunctionOverloads(symbolName);
            std::string out;
            for (const auto& fn : overloads) {
                if (!fn) continue;
                if (!out.empty()) out += "\n";
                out += analysis::functionSignatureLabel(*fn).text;
            }
            if (!out.empty()) return out;
        }

        // Bare class -> full class summary.
        if (classReg) {
            auto cls = classReg->findClass(symbolName);
            if (cls) return formatClassHover(*cls);
        }

        // Bare interface -> interface summary.
        auto iface = doc->environment->findInterface(symbolName);
        if (iface) return formatInterfaceHover(*iface);

    } catch (...) {
        // Ignore errors
    }

    return std::nullopt;
}

std::vector<DocumentManager::SymbolInfo> DocumentManager::getDocumentSymbols(const std::string& uri) const {
    std::vector<SymbolInfo> symbols;

    auto doc = getDocument(uri);
    if (!doc || !doc->isParsed) {
        return symbols;
    }

    // Extract symbols from the symbol locations map populated during parsing
    for (const auto& [symbolName, location] : doc->symbolLocations) {
        SymbolInfo info;
        info.name = symbolName;
        info.line = location.line;
        info.column = location.column;

        // Determine symbol kind by checking the environment
        try {
            // Check if it's a class
            if (doc->environment && doc->environment->getClassRegistry()) {
                if (doc->environment->getClassRegistry()->hasClass(symbolName)) {
                    info.kind = "class";
                    symbols.push_back(info);
                    continue;
                }
            }

            // Check if it's a function
            if (doc->environment && doc->environment->getFunctionRegistry()) {
                auto funcDef = doc->environment->getFunctionRegistry()->findFunction(symbolName);
                if (funcDef) {
                    info.kind = "function";
                    symbols.push_back(info);
                    continue;
                }
            }

            // Check if it's a variable
            if (doc->environment) {
                auto varDef = doc->environment->findVariable(symbolName);
                if (varDef) {
                    info.kind = "variable";
                    symbols.push_back(info);
                    continue;
                }
            }

            // Default to "symbol" if we can't determine the kind
            info.kind = "symbol";
            symbols.push_back(info);

        } catch (...) {
            // Ignore errors, skip this symbol
        }
    }

    return symbols;
}

std::string DocumentManager::getVariableType(const std::string& uri, const std::string& varName, int line,
                                             const std::string& member) const {
    auto doc = getDocument(uri);
    if (!doc || !doc->isParsed) {
        return "";
    }
    // MYT-359 — the public getVariableType API is consumed by
    // MemberCompletionProvider, SignatureHelpHandler, and ReferencesHandler.
    // Route through the same AST-based ReceiverTypeResolver used by F12 /
    // hover so all four LSP paths agree on what a name's type is.
    ReceiverTypeResolver resolver(doc->environment, &doc->ast, line, /*cursorCol*/ 0);
    // MYT-533 — `member` is looked up on the result, so a `T` variable erases
    // to its bound.
    auto ut = resolver.eraseTypeParameter(resolver.lookupVariableType(varName), member);
    if (!ut) return "";
    // Mirror the legacy callers' expectation of an unwrapped base class name
    // (they each strip outer `<...>` themselves; arrays are unwrapped here).
    while (ut && ut->isArray()) ut = ut->getElementType();
    return ut ? ut->getName() : std::string{};
}

} // namespace mtype::lsp
