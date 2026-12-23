#include "CodeActionHandler.hpp"

#include "../imports/ImportOrganizer.hpp"
#include "../utils/TokenOffsets.hpp"

#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../../mType/constants/StdlibContract.hpp"
#include "../../../mType/token/TokenType.hpp"

#include <unordered_set>

// MYT-442 — the `source.organizeImports` action. The organizer
// (imports/ImportOrganizer) merges and sorts; this file decides what may be
// removed, closure-safe: a statement goes only when nothing it makes visible
// is referenced in the document, and only when that is certain.

namespace mtype::lsp {

namespace {

// Every identifier the document uses outside its import statements: type
// names, calls, `Cls::m` heads, annotation names after `@`, interpolation holes.
std::unordered_set<std::string> referencedNames(const Document& doc,
                                                const std::vector<imports::ImportStatement>& statements) {
    std::vector<bool> inImport(doc.tokens.size(), false);
    for (const auto& st : statements) {
        for (std::size_t i = st.firstToken; i <= st.lastToken && i < inImport.size(); ++i) inImport[i] = true;
    }
    const utils::TokenOffsets offsets(doc.content);
    std::unordered_set<std::string> names;
    for (std::size_t i = 0; i < doc.tokens.size(); ++i) {
        if (!inImport[i] && doc.tokens[i].type == token::TokenType::IDENTIFIER) names.insert(offsets.text(doc.tokens[i]));
    }
    return names;
}

// Removal needs a complete picture: the current text parsed and registered,
// every import resolved, and every token lexed. Otherwise sort and merge only.
bool canRemoveImports(const Document& doc) {
    return doc.lastParseSucceeded && doc.registrationSucceeded && doc.importSummary.complete
        && doc.tokensCoverContent();
}

bool isReferenced(const std::unordered_set<std::string>& used, const imports::ImportName& name) {
    return used.count(name.name) > 0 || (!name.alias.empty() && used.count(name.alias) > 0);
}

// MYT-718 — getClass() needs lib/reflect's Class without naming it. An import
// of it that was written stays: it may be the only way to the library.
bool callsGetClass(const Document& doc) {
    const auto* program = doc.ast.empty() ? nullptr
        : dynamic_cast<const ast::nodes::statements::ProgramNode*>(doc.ast.front().get());
    return program && program->getFirstGetClassCall().has_value();
}

} // namespace

CodeAction CodeActionHandler::organizeImportsAction(const std::string& uri) {
    CodeAction action;
    action.title = "Organize Imports";
    action.kind = "source.organizeImports";
    WorkspaceEdit edit;
    edit.changes[uri] = {};

    const auto* doc = documentManager_->getDocument(uri);
    if (doc) {
        const auto statements = imports::scanImports(doc->tokens, doc->content);
        imports::OrganizeOptions options;
        std::unordered_set<std::string> used;
        if (canRemoveImports(*doc)) {
            used = referencedNames(*doc, statements);
            if (callsGetClass(*doc)) used.insert(constants::stdlib::reflect::CLASS);
            options.removeStatement = [this, &uri, &used](const imports::ImportStatement& st) {
                for (const auto& name : st.names) {
                    if (isReferenced(used, name)) return false;
                }
                const auto visible = documentManager_->importVisibleNames(uri, st.path);
                if (!visible) return false;  // not certain: keep it
                for (const auto& name : *visible) {
                    if (used.count(name) > 0) return false;
                }
                return true;
            };
            options.dropName = [&used](const imports::ImportName& name) { return !isReferenced(used, name); };
        }
        if (auto organized = imports::organizeLeadingImports(doc->content, doc->tokens, options)) {
            const utils::TokenOffsets offsets(doc->content);
            TextEdit text;
            text.range.start = offsets.positionOf(organized->start);
            text.range.end = offsets.positionOf(organized->end);
            text.newText = std::move(organized->replacement);
            edit.changes[uri].push_back(std::move(text));
        }
    }
    action.edit = edit;
    return action;
}

} // namespace mtype::lsp
