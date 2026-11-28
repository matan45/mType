// MYT-535 — member completion after a lexer error, registered into
// CompletionHandlerTestSuite. A lexer error above the caret defeats every
// CompletionParse variant, so the line-text path answers, from the last good
// parse the document keeps.

#include "CompletionHandlerTestSuite.hpp"

#include "../src/DocumentManager.hpp"
#include "../src/utils/LSPTypes.hpp"
#include "CompletionTestHelpers.hpp"

#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

const std::string kDog =
    "class Dog {\n"
    "    public function bark(): void {}\n"
    "}\n"
    "Dog d = new Dog();\n";

struct LexerError {
    std::string label;
    std::string text;
};

const std::vector<LexerError> kLexerErrors = {
    {"a stray )", ")"},
    {"a stray }", "}"},
    {"a stray '", "'"},
    {"an unterminated string", "string s = \"oops"},
};

bool isDogList(const std::vector<CompletionItem>& items) {
    return hasItemWithLabel(items, "bark") && !hasItemWithLabel(items, "class");
}

} // namespace

void registerMyt535CompletionTests(LspTestHarness& harness) {

    harness.addTest("MYT-535 d. lists Dog's members below a lexer error", []() {
        for (const auto& error : kLexerErrors) {
            auto items = completeAfterEdit("file:///test/lex_above.mt",
                kDog + "d.bark();\n", kDog + error.text + "\nd.|\n");
            require(isDogList(items), error.label + " above the caret: bark() expected");
        }
    });

    harness.addTest("MYT-535 d. lists Dog's members above a lexer error", []() {
        // A guard, green before MYT-535 too: CompletionParse's CutAndClose
        // parses only the text up to the caret, so the error never lexes.
        for (const auto& error : kLexerErrors) {
            auto items = completeAfterEdit("file:///test/lex_below.mt",
                kDog + "d.bark();\n", kDog + "d.|\n" + error.text + "\n");
            require(isDogList(items), error.label + " below the caret: bark() expected");
        }
    });

    harness.addTest("MYT-535 the ticket's repro: a stray ) above item. lists the bound's members", []() {
        const std::string head =
            "class Fruit { public function crunch(): void {} }\n"
            "class Bag<T extends Fruit> {\n"
            "    public T item;\n"
            "    public function m(): void {\n";
        auto items = completeAfterEdit("file:///test/lex_repro.mt",
            head + "        item.crunch();\n    }\n}\n",
            head + "        )\n        item.|\n    }\n}\n");
        require(hasItemWithLabel(items, "crunch") && !hasItemWithLabel(items, "class"),
            "item is a T extends Fruit: crunch() expected");
    });
}

} // namespace mtype::lsp::test
