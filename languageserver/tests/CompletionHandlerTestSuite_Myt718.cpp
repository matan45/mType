// MYT-718 — completion of a bare name inside a class: the members that need no
// `this.` there, registered into CompletionHandlerTestSuite.

#include "CompletionHandlerTestSuite.hpp"

#include "../src/utils/LSPTypes.hpp"
#include "CompletionTestHelpers.hpp"

#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

constexpr int kMethod = static_cast<int>(CompletionItemKind::Method);
constexpr int kField = static_cast<int>(CompletionItemKind::Field);
constexpr int kFunction = static_cast<int>(CompletionItemKind::Function);

// Completes at the caret in `member`, the last member of Child.
std::vector<CompletionItem> completeIn(const std::string& member) {
    return completeMarked("file:///myt718.mt",
        "function shared(): void {}\n"
        "class Base {\n"
        "    protected int width;\n"
        "    private int secret;\n"
        "    public constructor() {}\n"
        "    public function grow(int by): int { return by; }\n"
        "    private function hidden(): void {}\n"
        "    public static function limit(): int { return 9; }\n"
        "}\n"
        "class Child extends Base {\n"
        "    private int height;\n"
        "    public static int made = 0;\n"
        "    private function step(): void {}\n"
        "    public function shared(): void {}\n"
        + member +
        "}\n");
}

void requireInstanceMembers(const std::vector<CompletionItem>& items) {
    for (const char* method : {"step", "grow", "limit", "toString"}) {
        require(hasItemWithKind(items, method, kMethod), std::string("should offer the method ") + method);
    }
    for (const char* field : {"height", "width", "made"}) {
        require(hasItemWithKind(items, field, kField), std::string("should offer the field ") + field);
    }
    for (const char* name : {"secret", "hidden"}) {
        require(!hasItemWithLabel(items, name), std::string("a parent's private member is not visible: ") + name);
    }
}

} // namespace

void registerMyt718CompletionTests(LspTestHarness& harness) {

    harness.addTest("MYT-718 a bare name in an instance method offers the class's members", []() {
        requireInstanceMembers(completeIn("    public function run(): void {\n        |\n    }\n"));
    });

    harness.addTest("MYT-718 the same while the name is typed, in an expression and in a constructor", []() {
        const auto typed = completeIn("    public function run(): void {\n        st|\n    }\n");
        require(hasItemWithKind(typed, "step", kMethod), "st should offer step");
        require(!hasItemWithLabel(typed, "grow"), "st should not offer grow");
        requireInstanceMembers(completeIn("    public function run(): void {\n        int n = |;\n    }\n"));
        requireInstanceMembers(completeIn("    public constructor() : super() {\n        |\n    }\n"));
    });

    harness.addTest("MYT-718 a bare name in a static method offers the statics only", []() {
        const auto items = completeIn("    public static function run(): void {\n        |\n    }\n");
        require(hasItemWithKind(items, "limit", kMethod), "should offer an inherited static method");
        require(hasItemWithKind(items, "made", kField), "should offer a static field");
        for (const char* name : {"step", "grow", "height", "width", "toString"}) {
            require(!hasItemWithLabel(items, name), std::string("needs an instance: ") + name);
        }
    });

    harness.addTest("MYT-718 a local hides a field, a method hides a function", []() {
        const auto items = completeIn(
            "    public function run(): void {\n        string height = \"\";\n        |\n    }\n");
        require(countLabel(items, "height") == 1 && !hasItemWithKind(items, "height", kField),
            "the local should be the only height");
        require(countLabel(items, "shared") == 1 && hasItemWithKind(items, "shared", kMethod),
            "the method should be the only shared");
        require(findItemWithLabel(items, "grow")->insertText == "grow(${1:by})$0", "a method inserts a call");
    });

    harness.addTest("MYT-718 outside a class a bare name offers no members", []() {
        const auto items = completeIn("}\nfunction free(): void {\n    |\n");
        require(hasItemWithKind(items, "shared", kFunction), "should offer the function");
        for (const char* name : {"step", "grow", "limit", "made", "toString"}) {
            require(!hasItemWithLabel(items, name), std::string("not visible outside the class: ") + name);
        }
    });
}

} // namespace mtype::lsp::test
