#include "ServerCapabilities.hpp"
#include "../handlers/SemanticTokensHandler.hpp"

namespace mtype::lsp
{
    namespace
    {
        json completionProvider()
        {
            return {
                // Lazy doc/detail enrichment via completionItem/resolve.
                // Each item carries a small `data` blob the client
                // echoes back so the server can rehydrate identity
                // without recomputing the full completion list.
                {"resolveProvider", true},
                // `@` triggers annotation completion (and `@alias`
                // inside import paths); `"` and `/` trigger import-path
                // completion; `:` is for the `::` static-member
                // operator — the editor client fires it only as `::`
                // and only outside comments/strings (MYT-424).
                {"triggerCharacters", json::array({".", ":", "\"", "/", "@"})}
            };
        }

        json semanticTokensProvider()
        {
            return {
                {
                    "legend", {
                        {"tokenTypes", SemanticTokensHandler::tokenTypes()},
                        {"tokenModifiers", SemanticTokensHandler::tokenModifiers()}
                    }
                },
                {"full", true}
            };
        }

        json signatureHelpProvider()
        {
            return {
                {"triggerCharacters", json::array({"(", ","})},
                {"retriggerCharacters", json::array({","})}
            };
        }
    }

    // No executeCommandProvider: the only command the server emits,
    // mtype.showReferences on code lenses, runs in the client, and a client
    // registers every advertised command itself (MYT-667).
    json serverCapabilities()
    {
        return {
            {"textDocumentSync", 1}, // Full sync
            {"completionProvider", completionProvider()},
            {"hoverProvider", true},
            {"definitionProvider", true},
            // Quick fixes, refactorings and (MYT-442) Organize Imports, which a
            // client can ask for alone through `context.only`.
            {
                "codeActionProvider", {
                    {"codeActionKinds", json::array({"quickfix", "refactor", "source.organizeImports"})}
                }
            },
            {"codeLensProvider", {{"resolveProvider", false}}},
            {"documentFormattingProvider", true},
            {"documentRangeFormattingProvider", false}, // TODO: Implement
            {"referencesProvider", true},
            // `prepareProvider` lets clients validate the cursor with
            // `textDocument/prepareRename` before popping the rename UI.
            {"renameProvider", {{"prepareProvider", true}}},
            {"signatureHelpProvider", signatureHelpProvider()},
            {"semanticTokensProvider", semanticTokensProvider()},
            // Boolean form: no `inlayHint/resolve`.
            {"inlayHintProvider", true},
            // Hierarchical DocumentSymbol[], for outlines and breadcrumbs.
            {"documentSymbolProvider", true},
            // Boolean form (no workspaceSymbol/resolve): responses already
            // carry full locations.
            {"workspaceSymbolProvider", true},
            // Direct syntactic calls between functions, methods and
            // constructors; see CallHierarchyHandler for the rules.
            {"callHierarchyProvider", true},
            // MYT-433 / MYT-435 — over the workspace type graph.
            {"implementationProvider", true},
            {"typeHierarchyProvider", true}
        };
    }
} // namespace mtype::lsp
