// MYT-535 — a lexer error (a stray or mismatched bracket, a stray `'`, an
// unterminated string) is a failed parse like any other, registered into
// DocumentManagerTestSuite: the document stays parsed with its last good
// AST, and the error is reported once. Its tokens stop at the error.

#include "DocumentManagerTestSuite.hpp"

#include "../src/DocumentManager.hpp"
#include "../../mType/diagnostics/ErrorCodeRegistry.hpp"
#include "../../mType/environment/registry/ClassDefinition.hpp"
#include "../../mType/environment/registry/ClassRegistry.hpp"
#include "../../mType/token/TokenType.hpp"
#include "TestFixtures.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

const std::string kDog =
    "class Dog {\n"                              // 0
    "    public function bark(): void {}\n"      // 1
    "}\n"                                        // 2
    "Dog d = new Dog();\n";                      // 3

struct LexerErrorEdit {
    std::string label;
    std::string text;     // the whole edited document
    std::string message;  // the lexer's message
};

// Each lexer error after the class, and as the first token: the parser
// lexes that one while it is constructed.
std::vector<LexerErrorEdit> lexerErrorEdits() {
    return {
        {"a stray )", kDog + ")\n", "Unmatched closing parenthesis"},
        {"a stray }", kDog + "}\n", "Unmatched closing brace"},
        {"a stray '", kDog + "'\n", "Unexpected character: '"},
        {"an unterminated string", kDog + "string s = \"oops\n", "Unterminated string literal"},
        {"a ) inside a method body",
            "class Dog {\n"
            "    public function bark(): void {\n"
            "        )\n"
            "    }\n"
            "}\n"
            "Dog d = new Dog();\n",
            "Mismatched bracket: expected '}' but found ')'"},
        {"a ) as the first token", ")\n" + kDog, "Unmatched closing parenthesis"},
        {"a } as the first token", "}\n" + kDog, "Unmatched closing brace"},
        {"a ' as the first token", "'\n" + kDog, "Unexpected character: '"},
        {"a string as the first token", "\"oops\n" + kDog, "Unterminated string literal"},
    };
}

bool tokensStopEarly(const Document& doc) {
    return doc.tokens.empty() || doc.tokens.back().type != token::TokenType::END;
}

std::size_t countWithCode(const Document& doc, const ::diagnostics::ErrorCode& code) {
    return static_cast<std::size_t>(std::count_if(doc.diagnostics.begin(), doc.diagnostics.end(),
        [&](const ::diagnostics::Diagnostic& d) { return d.code == &code; }));
}

std::size_t countWithMessage(const Document& doc, const std::string& message) {
    return static_cast<std::size_t>(std::count_if(doc.diagnostics.begin(), doc.diagnostics.end(),
        [&](const ::diagnostics::Diagnostic& d) { return d.message == message; }));
}

bool registersDog(const Document& doc) {
    return doc.environment && doc.environment->getClassRegistry()
        && doc.environment->getClassRegistry()->findClass("Dog") != nullptr;
}

} // namespace

void registerMyt535DocumentManagerTests(LspTestHarness& harness) {

    harness.addTest("MYT-535 a lexer error keeps the last good parse and is reported once", []() {
        for (const auto& edit : lexerErrorEdits()) {
            const std::string uri = "file:///test/lex_error.mt";
            auto docMgr = makeDocManager(uri, kDog + "d.bark();\n");
            const auto before = docMgr->getDocument(uri)->parseGeneration;
            require(docMgr->updateDocument(uri, edit.text, 2) == UpdateResult::Applied,
                edit.label + ": the edit should apply");
            const Document& doc = *docMgr->getDocument(uri);

            require(doc.isParsed, edit.label + ": the document is still parsed");
            require(!doc.lastParseSucceeded, edit.label + ": the current text didn't parse");
            require(doc.parseGeneration > before, edit.label + ": the parse ran (new generation)");
            require(!doc.ast.empty() && registersDog(doc), edit.label + ": the last good AST is kept");
            require(doc.diagnostics.size() == 1,
                edit.label + ": one diagnostic, got " + std::to_string(doc.diagnostics.size()));
            require(doc.diagnostics[0].message == edit.message,
                edit.label + ": unexpected message '" + doc.diagnostics[0].message + "'");
            require(doc.diagnostics[0].code == &::diagnostics::codes::ParseInvalidSyntax,
                edit.label + ": a syntax error (MT-E0005)");
            require(tokensStopEarly(doc), edit.label + ": the tokens stop at the error");
        }
    });

    harness.addTest("MYT-535 a first parse that hits a lexer error is still a parse", []() {
        const std::string uri = "file:///test/lex_first.mt";
        auto docMgr = makeDocManager(uri, kDog + ")\n");
        const Document& doc = *docMgr->getDocument(uri);
        require(doc.isParsed, "the parse ran");
        require(!doc.lastParseSucceeded && doc.ast.empty(), "no good parse to keep");
        require(doc.diagnostics.size() == 1,
            "the lexer error once, got " + std::to_string(doc.diagnostics.size()));
    });

    harness.addTest("MYT-535 a lexer error below a parser error is reported too", []() {
        // The parse stops at `int a = ;`, before the lookahead (8 tokens)
        // reaches the `)`: only the token pass meets the lexer error.
        const std::string uri = "file:///test/lex_below.mt";
        auto docMgr = makeDocManager(uri, kDog);
        docMgr->updateDocument(uri, kDog + "int a = ;\nint b = 1;\nint c = 2;\n)\n", 2);
        const Document& doc = *docMgr->getDocument(uri);
        require(doc.isParsed, "the document is still parsed");
        require(doc.diagnostics.size() == 2,
            "the parser error and the lexer error, got " + std::to_string(doc.diagnostics.size()));
        require(countWithMessage(doc, "Unmatched closing parenthesis") == 1, "the lexer error once");
    });

    harness.addTest("MYT-535 a lexer error the parse never reaches gives no unresolved-type squiggle", []() {
        // Parser::parseProgram stops after 1000 top-level statements, so the
        // parse succeeds and only the token pass meets the `)`. The
        // unresolved-type analyzer places squiggles by token: on a partial
        // list it must not run.
        std::string text = "Missing m = null;\n";
        for (int i = 0; i < 1004; ++i) {
            text += "int v" + std::to_string(i) + " = " + std::to_string(i) + ";\n";
        }
        const std::string uri = "file:///test/lex_cap.mt";

        auto control = makeDocManager(uri, text);
        require(control->getDocument(uri)->lastParseSucceeded, "precondition: the text parses");
        require(countWithCode(*control->getDocument(uri), ::diagnostics::codes::NameUndefinedClass) >= 1,
            "precondition: without a lexer error, Missing is flagged");

        auto docMgr = makeDocManager(uri, text + ")\n");
        const Document& doc = *docMgr->getDocument(uri);
        require(doc.isParsed, "the document is parsed");
        require(doc.lastParseSucceeded, "the capped parse succeeded: its AST is the current text's");
        require(tokensStopEarly(doc), "the token pass stops at the )");
        require(countWithCode(doc, ::diagnostics::codes::ParseInvalidSyntax) == 1,
            "the lexer error is reported once");
        require(countWithCode(doc, ::diagnostics::codes::NameUndefinedClass) == 0,
            "no unresolved-type diagnostic from a partial token list");
    });

    harness.addTest("MYT-535 hover, definition and symbols keep the last good parse after a lexer error", []() {
        // Each query was gated on isParsed, which a lexer error used to clear.
        const std::string uri = "file:///test/lex_queries.mt";
        auto docMgr = makeDocManager(uri, kDog + "d.bark();\n");
        auto answers = [&](const std::string& when) {
            require(docMgr->getTypeInfo(uri, 0, 7).has_value(), when + ": hover on Dog");
            require(docMgr->findDefinition(uri, 3, 1).has_value(), when + ": definition of Dog");
            const auto symbols = docMgr->getDocumentSymbols(uri);
            require(std::any_of(symbols.begin(), symbols.end(),
                        [](const DocumentManager::SymbolInfo& s) { return s.name == "Dog"; }),
                when + ": Dog among the document symbols");
        };
        answers("precondition, before the edit");
        docMgr->updateDocument(uri, kDog + ")\n", 2);
        answers("after a stray )");
    });
}

} // namespace mtype::lsp::test
