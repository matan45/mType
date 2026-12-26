#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <vector>

// Include necessary headers
#include "../../mType/token/Token.hpp"
#include "../../mType/lexer/Lexer.hpp"
#include "../../mType/parser/Parser.hpp"
#include "../../mType/environment/Environment.hpp"
#include "../../mType/services/ImportManager.hpp"
#include "../../mType/ast/ASTNode.hpp"
#include "../../mType/diagnostics/Diagnostic.hpp"
#include "analysis/ImportSummary.hpp"
#include "utils/TokenOffsets.hpp"

namespace mtype::lsp {

// Forward declarations
class SymbolRegistrationVisitor;
class ImportResolver;
class ProjectConfigProvider;

// Symbol location tracking for go-to-definition
struct SymbolLocationInfo {
    std::string uri;
    int line;
    int column;
    std::string className; // For methods: which class they belong to (empty for top-level symbols)
};

struct Document {
    // `tokenOffsets` borrows `content`, so a document stays where it is.
    Document() = default;
    Document(const Document&) = delete;
    Document& operator=(const Document&) = delete;

    std::string uri;
    std::string content;
    int version = 0;

    // Parsed representation
    std::unique_ptr<lexer::Lexer> lexer;
    std::unique_ptr<parser::Parser> parser;
    std::shared_ptr<environment::Environment> environment;
    std::vector<std::unique_ptr<ast::ASTNode>> ast;

    // State
    // True once a parse has RUN — also after a failed one, which keeps the
    // last good AST and re-registers it, lexer errors included (MYT-535).
    // Whether the current text parsed is lastParseSucceeded.
    bool isParsed = false;
    // MYT-428 — the current `content` parsed: `ast` and `environment` are
    // its own, not the last good parse's (or empty, if it never parsed).
    bool lastParseSucceeded = false;
    // MYT-442 — that parse's symbols also registered without an error, so
    // the environment is complete (Organize Imports removes nothing otherwise).
    bool registrationSucceeded = false;
    // MYT-35 — diagnostics are stored as the shared core model. Both
    // parser and semantic-analysis exceptions get converted at the
    // catch site (DocumentManager::parseDocument) via
    // diagnostics::fromException, so the LSP DiagnosticsHandler can
    // emit precise locations and codes without ever string-parsing
    // an exception's `what()`.
    std::vector<diagnostics::Diagnostic> diagnostics;
    // The current `content`'s tokens. After a lexer error, only those before
    // it, with no trailing END (MYT-535): see tokensCoverContent().
    std::vector<token::Token> tokens;
    // MYT-756 — where those tokens are in `content`, set along with them.
    std::optional<utils::TokenOffsets> tokenOffsets;

    // MYT-535 — whether `tokens` lexed all of `content`. A feature that must
    // see every occurrence of a name (rename) can't trust a partial list.
    bool tokensCoverContent() const {
        return !tokens.empty() && tokens.back().type == token::TokenType::END;
    }

    // Symbol location tracking for go-to-definition
    std::unordered_map<std::string, SymbolLocationInfo> symbolLocations;

    // What this document's imports make visible, from the last parse
    // (MYT-440). Unresolved-type diagnostics only run when it's complete.
    ImportSummary importSummary;

    // MYT-426 — a copy loaded from disk for a search, not an editor
    // buffer: it never stands in for the file's disk text in imports.
    bool diskSnapshot = false;

    // MYT-426 — bumped by every parse, unique across documents. A re-parse
    // caused by an import change keeps `version`, so caches of results
    // derived from the environment key on this instead.
    std::uint64_t parseGeneration = 0;

    // MYT-756 — the editor changed the text of a file it imports, directly or
    // not, since the last parse: the diagnostics may not be right any more.
    bool importsChanged = false;
};

// Outcome of DocumentManager::updateDocument (MYT-422).
enum class UpdateResult {
    Applied,  // the new content replaced the old one and was re-parsed
    Stale,    // the version is not newer than the stored one: nothing changed
    NotOpen   // no document with this URI is open: nothing changed
};

class DocumentManager {
public:
    DocumentManager();
    ~DocumentManager(); // Explicitly declared to handle unique_ptr with forward-declared type

    // An editor buffer: its text also replaces the file's disk text for
    // every document that imports it (MYT-426).
    void openDocument(const std::string& uri, const std::string& content, int version);
    // A file loaded from disk for a workspace-wide search (analysis::ReferenceCandidates).
    // It is parsed like any document but never shadows disk in imports, and
    // is not checked for problems.
    void openDiskSnapshot(const std::string& uri, const std::string& content);
    // Applies a full-content change. LSP versions only increase, so a version that is not newer
    // than the stored one (a stale or duplicate change) is ignored and reported as Stale. didOpen
    // (openDocument) replaces the document unconditionally and so resets the baseline.
    UpdateResult updateDocument(const std::string& uri, const std::string& content, int version);
    // Returns true when an editor buffer that differed from disk was
    // dropped: documents importing it hold unsaved text until re-parsed.
    bool closeDocument(const std::string& uri);

    void setProjectConfig(std::shared_ptr<ProjectConfigProvider> config);

    Document* getDocument(const std::string& uri);
    const Document* getDocument(const std::string& uri) const;

    // MYT-294 — enumerate every open document URI. Rename uses this to
    // walk all live editor buffers when computing cross-file edits;
    // the workspace symbol index alone is not enough because it only
    // tracks files that *declare* top-level symbols, missing files
    // that only *use* the symbol being renamed.
    std::vector<std::string> getAllOpenUris() const;

    // Parse document with full semantic analysis
    void parseDocument(const std::string& uri);

    // MYT-756 — a document whose `importsChanged` is set, nullopt when there is
    // none. A re-parse brings it up to date. DocumentManager_Imports.cpp.
    std::optional<std::string> staleImporter() const;

    // Forget every parsed import. Call when the project configuration
    // changes, before re-parsing open documents. Editor buffers are kept.
    void clearImportCache();

    // A `.mt` file changed on disk (MYT-426): a content change drops only
    // that file's parsed import; a created or deleted file drops them all.
    // Call before re-parsing open documents.
    void importFileChanged(const std::string& uri, bool existenceChanged);

    // MYT-442 — every name `import ... from "<importPath>"` in the document
    // `uri` makes visible (ImportResolver::visibleNamesThrough); nullopt when
    // that isn't certain. DocumentManager_Imports.cpp.
    std::optional<std::unordered_set<std::string>> importVisibleNames(const std::string& uri,
                                                                      const std::string& importPath);

    // MYT-756 — the file that `import ... from "<importPath>"` names in the
    // file `filePath`, as a canonical path; "" for none. DocumentManager_Imports.cpp.
    std::string importedFile(const std::string& filePath, const std::string& importPath) const;

    // Query methods
    std::string getWordAtPosition(const std::string& uri, int line, int character) const;
    std::vector<std::string> getIdentifiersInScope(const std::string& uri, int line) const;
    std::string getVariableType(const std::string& uri, const std::string& varName, int line,
                                const std::string& member) const;

    // Semantic query methods
    struct SymbolLocation {
        std::string uri;
        int line;
        int column;
    };

    // Find the definition of a symbol at the given position
    std::optional<SymbolLocation> findDefinition(const std::string& uri, int line, int character) const;

    // Get type information for a symbol at the given position
    std::optional<std::string> getTypeInfo(const std::string& uri, int line, int character) const;

    // Get all symbols in a document
    struct SymbolInfo {
        std::string name;
        std::string kind; // "class", "function", "variable", etc.
        int line;
        int column;
    };
    std::vector<SymbolInfo> getDocumentSymbols(const std::string& uri) const;

private:
    std::unordered_map<std::string, std::unique_ptr<Document>> documents_;
    std::unique_ptr<ImportResolver> importResolver_;
    std::uint64_t parseCount_ = 0; // source of Document::parseGeneration

    void addDocument(const std::string& uri, const std::string& content, int version,
                     bool diskSnapshot);
    // Hands the text to the imports and marks the documents that saw another one.
    void setOpenBuffer(const std::string& uri, const std::string& content);

    std::string extractWordAtPosition(const std::string& content, int line, int character) const;

    // MYT-357 — rich hover formatting helpers. classifyCallContext probes the
    // text immediately preceding the hovered word so getTypeInfo can route to
    // the right registry: `new X(...)`, `obj.x`, and `Class::x` each map to a
    // different lookup. Function, constructor and method lines come from
    // analysis/SignatureLabel, which signature help shares (MYT-429).
    struct CallContext {
        enum class Kind { Bare, Constructor, Method, StaticMethod };
        Kind kind = Kind::Bare;
        std::string receiver;
        // When receiver is itself a `Class::field` static access (e.g.
        // `Audio::sndChord.play()`), this holds the class name so the method
        // branch can resolve the field's declared type.
        std::string receiverClass;
    };

    CallContext classifyCallContext(const std::string& content, int line, int character) const;
    std::optional<std::string> memberHoverAt(const Document& doc, const CallContext& ctx,
                                             int line, int character,
                                             const std::string& symbolName) const;
    std::string formatClassHover(const runtimeTypes::klass::ClassDefinition& cls) const;
    std::string formatInterfaceHover(const runtimeTypes::klass::InterfaceDefinition& iface) const;
};

} // namespace mtype::lsp
