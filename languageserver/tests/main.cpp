#include "LspTestHarness.hpp"

// Phase 1: Pure function suites
#include "LSPTypesTestSuite.hpp"
#include "JsonRpcTestSuite.hpp"
#include "MessageReaderTestSuite.hpp"
#include "UriUtilsTestSuite.hpp"
#include "LspDiagnosticConverterTestSuite.hpp"
#include "FormattingHandlerTestSuite.hpp"
#include "SourceSegmenterTestSuite.hpp"

// Phase 2: Core component suites
#include "BestEffortLexerTestSuite.hpp"
#include "DocumentManagerTestSuite.hpp"
#include "WorkspaceSymbolIndexTestSuite.hpp"
#include "TypeGraphTestSuite.hpp"

// Phase 3: Handler suites
#include "CompletionHandlerTestSuite.hpp"
#include "CodeActionHandlerTestSuite.hpp"
#include "HoverHandlerTestSuite.hpp"
#include "DefinitionHandlerTestSuite.hpp"
#include "DiagnosticsHandlerTestSuite.hpp"
#include "CodeLensHandlerTestSuite.hpp"
#include "LongFileTestSuite.hpp"
#include "ReferencesHandlerTestSuite.hpp"
#include "RenameHandlerTestSuite.hpp"
#include "NameUsesTestSuite.hpp"
#include "SignatureHelpHandlerTestSuite.hpp"
#include "CallSiteScannerTestSuite.hpp"
#include "SemanticTokensHandlerTestSuite.hpp"
#include "InlayHintHandlerTestSuite.hpp"
#include "DocumentSymbolHandlerTestSuite.hpp"
#include "WorkspaceSymbolHandlerTestSuite.hpp"
#include "CallHierarchyHandlerTestSuite.hpp"
#include "ImplementationHandlerTestSuite.hpp"
#include "TypeHierarchyHandlerTestSuite.hpp"

// Phase 4: Analysis suites
#include "SymbolRegistrationVisitorTestSuite.hpp"
#include "ReceiverTypeResolverTestSuite.hpp"
#include "AstPositionIndexTestSuite.hpp"
#include "InterfaceHierarchyWalkerTestSuite.hpp"
#include "TypeHierarchyTestSuite.hpp"
#include "CompletionParseTestSuite.hpp"
#include "ScopeResolverTestSuite.hpp"

// Phase 5: Filesystem-dependent suites
#include "PathCompletionHandlerTestSuite.hpp"
#include "MtFileWalkerTestSuite.hpp"
#include "ProjectConfigProviderTestSuite.hpp"
#include "ImportResolverTestSuite.hpp"
#include "ImportEditsTestSuite.hpp"
#include "OrganizeImportsTestSuite.hpp"
#include "ImplicitReflectionTestSuite.hpp"
#include "FormattingCorpusTestSuite.hpp"
#include "UnresolvedTypeAnalyzerTestSuite.hpp"
#include "UnresolvedTypeSweepTestSuite.hpp"
#include "MissingImportEndToEndTestSuite.hpp"

// Phase 6: Server smoke test
#include "MTypeLanguageServerTestSuite.hpp"
#include "ProtocolTestSuite.hpp"
#include "StackSizedThreadTestSuite.hpp"

#include "../../mType/util/StandardLibraryLocations.hpp"

#include <cstring>
#include <iostream>
#include <string>

#define RUN_SUITE(filterName, displayName, SuiteClass) \
    if (shouldRun(filterName)) { \
        mtype::lsp::test::LspTestHarness harness(displayName); \
        mtype::lsp::test::SuiteClass suite; \
        suite.registerTests(harness); \
        totalFailures += harness.runAll(); \
    }

int main(int argc, char* argv[]) {
    std::string suiteFilter;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--suite") == 0 && i + 1 < argc) {
            suiteFilter = argv[++i];
        }
    }

    int totalFailures = 0;

    // MYT-718 — neither this machine's MTYPE_LIB nor the build folder may
    // change a result; a test that needs a library sets one.
    util::StandardLibraryLocations::replaceForTests(util::StandardLibraryLocations{});

    auto shouldRun = [&](const std::string& name) {
        return suiteFilter.empty() || name == suiteFilter;
    };

    // Phase 1: Pure function suites
    RUN_SUITE("lsptypes", "LSPTypes Tests", LSPTypesTestSuite)
    RUN_SUITE("jsonrpc", "JsonRpc Tests", JsonRpcTestSuite)
    RUN_SUITE("messagereader", "MessageReader Tests", MessageReaderTestSuite)
    RUN_SUITE("uriutils", "UriUtils Tests", UriUtilsTestSuite)
    RUN_SUITE("diagnosticconverter", "LspDiagnosticConverter Tests", LspDiagnosticConverterTestSuite)
    RUN_SUITE("formatting", "FormattingHandler Tests", FormattingHandlerTestSuite)
    RUN_SUITE("sourcesegmenter", "SourceSegmenter Tests", SourceSegmenterTestSuite)

    // Phase 2: Core components
    RUN_SUITE("besteffortlexer", "BestEffortLexer Tests", BestEffortLexerTestSuite)
    RUN_SUITE("documentmanager", "DocumentManager Tests", DocumentManagerTestSuite)
    RUN_SUITE("workspacesymbolindex", "WorkspaceSymbolIndex Tests", WorkspaceSymbolIndexTestSuite)
    RUN_SUITE("typegraph", "TypeGraph Tests", TypeGraphTestSuite)

    // Phase 3: Handlers
    RUN_SUITE("completion", "CompletionHandler Tests", CompletionHandlerTestSuite)
    RUN_SUITE("codeaction", "CodeActionHandler Tests", CodeActionHandlerTestSuite)
    RUN_SUITE("hover", "HoverHandler Tests", HoverHandlerTestSuite)
    RUN_SUITE("definition", "DefinitionHandler Tests", DefinitionHandlerTestSuite)
    RUN_SUITE("diagnostics", "DiagnosticsHandler Tests", DiagnosticsHandlerTestSuite)
    RUN_SUITE("codelens", "CodeLensHandler Tests", CodeLensHandlerTestSuite)
    RUN_SUITE("references", "ReferencesHandler Tests", ReferencesHandlerTestSuite)
    RUN_SUITE("rename", "RenameHandler Tests", RenameHandlerTestSuite)
    RUN_SUITE("nameuses", "NameUses Tests", NameUsesTestSuite)
    RUN_SUITE("longfile", "Long File Tests", LongFileTestSuite)
    RUN_SUITE("signaturehelp", "SignatureHelpHandler Tests", SignatureHelpHandlerTestSuite)
    RUN_SUITE("callsitescanner", "CallSiteScanner Tests", CallSiteScannerTestSuite)
    RUN_SUITE("semantictokens", "SemanticTokensHandler Tests", SemanticTokensHandlerTestSuite)
    RUN_SUITE("inlayhint", "InlayHintHandler Tests", InlayHintHandlerTestSuite)
    RUN_SUITE("documentsymbol", "DocumentSymbolHandler Tests", DocumentSymbolHandlerTestSuite)
    RUN_SUITE("workspacesymbol", "WorkspaceSymbolHandler Tests", WorkspaceSymbolHandlerTestSuite)
    RUN_SUITE("callhierarchy", "CallHierarchyHandler Tests", CallHierarchyHandlerTestSuite)
    RUN_SUITE("implementation", "ImplementationHandler Tests", ImplementationHandlerTestSuite)
    RUN_SUITE("typehierarchyhandler", "TypeHierarchyHandler Tests", TypeHierarchyHandlerTestSuite)

    // Phase 4: Analysis
    RUN_SUITE("symbolregistration", "SymbolRegistrationVisitor Tests", SymbolRegistrationVisitorTestSuite)
    RUN_SUITE("receivertyperesolver", "ReceiverTypeResolver Tests", ReceiverTypeResolverTestSuite)
    RUN_SUITE("astpositionindex", "AstPositionIndex Tests", AstPositionIndexTestSuite)
    RUN_SUITE("interfacehierarchy", "InterfaceHierarchyWalker Tests", InterfaceHierarchyWalkerTestSuite)
    RUN_SUITE("typehierarchy", "TypeHierarchy Tests", TypeHierarchyTestSuite)
    RUN_SUITE("completionparse", "CompletionParse Tests", CompletionParseTestSuite)
    RUN_SUITE("scoperesolver", "ScopeResolver Tests", ScopeResolverTestSuite)

    // Phase 5: Filesystem-dependent
    RUN_SUITE("pathcompletion", "PathCompletionHandler Tests", PathCompletionHandlerTestSuite)
    RUN_SUITE("mtfilewalker", "MtFileWalker Tests", MtFileWalkerTestSuite)
    RUN_SUITE("projectconfig", "ProjectConfigProvider Tests", ProjectConfigProviderTestSuite)
    RUN_SUITE("importresolver", "ImportResolver Tests", ImportResolverTestSuite)
    RUN_SUITE("importedits", "Import Edits Tests", ImportEditsTestSuite)
    RUN_SUITE("organizeimports", "Organize Imports Tests", OrganizeImportsTestSuite)
    RUN_SUITE("implicitreflection", "Implicit Reflection Tests", ImplicitReflectionTestSuite)
    RUN_SUITE("formattingcorpus", "Formatting Corpus Tests", FormattingCorpusTestSuite)
    RUN_SUITE("unresolvedtypes", "Unresolved Type Diagnostics Tests", UnresolvedTypeAnalyzerTestSuite)
    RUN_SUITE("unresolvedtypesweep", "Unresolved Type Sweep Tests", UnresolvedTypeSweepTestSuite)
    RUN_SUITE("missingimporte2e", "Missing Import End-to-End Tests", MissingImportEndToEndTestSuite)

    // Phase 6: Server smoke test
    RUN_SUITE("server", "MTypeLanguageServer Tests", MTypeLanguageServerTestSuite)
    RUN_SUITE("protocol", "Protocol Tests", ProtocolTestSuite)
    RUN_SUITE("stacksizedthread", "StackSizedThread Tests", StackSizedThreadTestSuite)

    std::cout << "\n========================================\n";
    if (totalFailures == 0) {
        std::cout << "All tests passed.\n";
    } else {
        std::cout << totalFailures << " test(s) failed.\n";
    }

    return totalFailures > 0 ? 1 : 0;
}
