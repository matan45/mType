// MYT-724 — member completion on a promise, registered into
// CompletionHandlerTestSuite: the built-in Promise is an Object, so its members
// are Object's; a class the program declares under that name wins.

#include "CompletionHandlerTestSuite.hpp"

#include "CompletionTestHelpers.hpp"

#include <string>

namespace mtype::lsp::test {

namespace {

const std::string kJob =
    "class Done {}\n"
    "class Job {\n"
    "    public function async make(): Promise<Done> { return new Done(); }\n"
    "}\n";

void requireObjectMembers(const std::vector<CompletionItem>& items, const std::string& where) {
    for (const char* name : {"toString", "equals", "hashCode", "getClass"}) {
        require(hasItemWithLabel(items, name), where + " should offer " + name + "()");
    }
}

} // namespace

void registerMyt724CompletionTests(LspTestHarness& harness) {

    harness.addTest("MYT-724 a Promise variable offers Object's methods", []() {
        auto items = completeMarked("file:///t.mt", kJob + "Promise<Done> p = new Job().make();\np.|hashCode();\n");
        requireObjectMembers(items, "a Promise<Done>");
        require(!hasItemWithLabel(items, "class"), "a member list should not offer the keyword class");
    });

    harness.addTest("MYT-724 an async call mid-edit offers Object's methods", []() {
        auto items = completeAfterEdit("file:///t.mt", kJob + "new Job().make().hashCode();\n",
                                       kJob + "new Job().make().|\n");
        requireObjectMembers(items, "new Job().make().");
    });

    harness.addTest("MYT-724 a declared Promise class keeps its own members", []() {
        auto items = completeMarked("file:///t.mt",
            "class Promise<T> { public function mine(): int { return 1; } }\n"
            "Promise<Object> p = new Promise<Object>();\np.|mine();\n");
        require(hasItemWithLabel(items, "mine"), "the declared class's method should be offered");
    });
}

} // namespace mtype::lsp::test
