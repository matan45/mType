#include "CallSiteScannerTestSuite.hpp"
#include "../src/analysis/CallSiteScanner.hpp"

#include <string>

namespace mtype::lsp::test {

namespace {

using analysis::CalleeKind;
using analysis::CallSite;

// The call at the END of `text` (the caret follows its last character).
std::optional<CallSite> callAtEnd(const std::string& text) {
    int line = 0;
    std::size_t lineStart = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\n') {
            ++line;
            lineStart = i + 1;
        }
    }
    return analysis::findCallSite(text, line, static_cast<int>(text.size() - lineStart));
}

void requireCall(const std::optional<CallSite>& site, CalleeKind kind, const std::string& name,
                 int activeParameter, const std::string& what) {
    require(site.has_value(), what + ": expected a call");
    require(site->kind == kind, what + ": wrong callee kind for '" + site->name + "'");
    require(site->name == name, what + ": expected callee '" + name + "', got '" + site->name + "'");
    require(site->activeParameter == activeParameter,
        what + ": expected argument " + std::to_string(activeParameter) + ", got "
            + std::to_string(site->activeParameter));
}

void registerArgumentCounting(LspTestHarness& harness) {
    harness.addTest("plain call counts top-level commas", []() {
        requireCall(callAtEnd("foo(a, b, "), CalleeKind::Function, "foo", 2, "foo(a, b, ");
        requireCall(callAtEnd("foo("), CalleeKind::Function, "foo", 0, "foo(");
    });

    harness.addTest("caret mid-line reads only the text before it", []() {
        requireCall(analysis::findCallSite("foo(1, 2);\n", 0, 5), CalleeKind::Function, "foo", 0, "foo(1|");
    });

    harness.addTest("a nested call keeps its commas", []() {
        requireCall(callAtEnd("foo(bar(1, 2), "), CalleeKind::Function, "foo", 1, "after the nested call");
        requireCall(callAtEnd("foo(bar(1, "), CalleeKind::Function, "bar", 1, "inside the nested call");
    });

    harness.addTest("lambda parameters and arguments", []() {
        requireCall(callAtEnd("foo((a, b) -> a, "), CalleeKind::Function, "foo", 1, "after a lambda");
        requireCall(callAtEnd("foo((a, b"), CalleeKind::Function, "foo", 0, "inside a lambda's parameters");
    });

    harness.addTest("a lambda block body is not an argument list", []() {
        require(!callAtEnd("foo(() -> { x = 1; ").has_value(), "a statement inside a lambda block");
        requireCall(callAtEnd("foo(() -> { bar(1, "), CalleeKind::Function, "bar", 1, "a call inside the block");
    });

    harness.addTest("commas inside strings are not separators", []() {
        requireCall(callAtEnd("foo(\"a, b, c\", "), CalleeKind::Function, "foo", 1, "after a string");
        requireCall(callAtEnd("foo(\"a, b"), CalleeKind::Function, "foo", 0, "inside an open string");
        requireCall(callAtEnd("foo(\"x\\\", y\", "), CalleeKind::Function, "foo", 1, "escaped quote");
    });

    harness.addTest("commas inside an interpolated string are not separators", []() {
        requireCall(callAtEnd("foo($\"{a}, {b}\", "), CalleeKind::Function, "foo", 1, "interpolation");
    });

    harness.addTest("type arguments keep their commas", []() {
        requireCall(callAtEnd("foo(new Map<String, Item>(), "), CalleeKind::Function, "foo", 1, "new Map<K, V>()");
        requireCall(callAtEnd("foo<A, B>(x, "), CalleeKind::Function, "foo", 1, "explicit type arguments");
        requireCall(callAtEnd("foo(new Map<String, "), CalleeKind::Function, "foo", 0, "open type arguments");
        requireCall(callAtEnd("foo(new Map<String, List<Item>>(), "), CalleeKind::Function, "foo", 1, ">> closer");
    });

    harness.addTest("comparisons are not type arguments", []() {
        requireCall(callAtEnd("foo(a < b, c > d, "), CalleeKind::Function, "foo", 2, "closed comparison");
        requireCall(callAtEnd("foo(a < b, "), CalleeKind::Function, "foo", 1, "open comparison");
        requireCall(callAtEnd("foo(MAX < n, m, "), CalleeKind::Function, "foo", 2, "open comparison, capitalized");
        requireCall(callAtEnd("for (int i = 0; i < f(1, "), CalleeKind::Function, "f", 1, "a < before a call");
    });

    harness.addTest("multi-line argument lists", []() {
        requireCall(callAtEnd("foo(1,\n    2,\n    "), CalleeKind::Function, "foo", 2, "three lines");
        requireCall(callAtEnd("foo(a, // note, here\n    "), CalleeKind::Function, "foo", 1, "comment");
    });

    harness.addTest("whether the current argument has text", []() {
        require(!callAtEnd("foo(")->argumentTyped, "foo(|");
        require(callAtEnd("foo(5")->argumentTyped, "foo(5|");
        require(!callAtEnd("foo(a, ")->argumentTyped, "foo(a, |");
        require(callAtEnd("foo(a, b")->argumentTyped, "foo(a, b|");
        require(callAtEnd("foo(g(1), h")->argumentTyped, "after a nested call");
    });

    harness.addTest("a lexer error on an earlier line doesn't hide later calls", []() {
        requireCall(callAtEnd("function g() {\n    bar(1,\n}\nfunction h() {\n    foo(1, "),
            CalleeKind::Function, "foo", 1, "an unfinished call above, closed by }");
        requireCall(callAtEnd("if (a)) {\n}\nfoo(1, 2, "), CalleeKind::Function, "foo", 2, "a stray )");
        requireCall(callAtEnd("foo(\"open string, "), CalleeKind::Function, "foo", 0, "an open string on the caret's line");
    });

    harness.addTest("a statement end abandons an open call", []() {
        require(!callAtEnd("foo(1; ").has_value(), "after ;");
        require(!callAtEnd("int x = 5;").has_value(), "no call at all");
    });

    harness.addTest("a for header inside a lambda block can't close the call around it", []() {
        // The header's `;` drops its `(` frame; its `)` must not then close foo's.
        requireCall(callAtEnd("foo(() -> { for (int i = 0; i < 3; i++) { } }, "),
            CalleeKind::Function, "foo", 1, "a for loop in a lambda block");
    });
}

void registerCallees(LspTestHarness& harness) {
    harness.addTest("method calls carry their receiver text", []() {
        auto site = callAtEnd("p.move(1, ");
        requireCall(site, CalleeKind::Method, "move", 1, "p.move");
        require(site->receiverText == "p", "receiver: " + site->receiverText);
        require(callAtEnd("p?.move(")->receiverText == "p", "safe navigation");
        require(callAtEnd("a.b().c(")->receiverText == "a.b()", "chained call");
        require(callAtEnd("arr[0].m(")->receiverText == "arr[0]", "indexed receiver");
        require(callAtEnd("new Foo().bar(")->receiverText == "new Foo()", "new receiver");
        require(callAtEnd("x.list<Item>().get(")->receiverText == "x.list<Item>()", "generic call in the chain");
        require(callAtEnd("super.m(")->receiverText == "super", "super receiver");
        require(callAtEnd("this.m(")->receiverText == "this", "this receiver");
        require(callAtEnd("\"a,b\".length(")->receiverText == "\"a,b\"", "string receiver");
        require(callAtEnd("$\"abc\".length(")->receiverText == "$\"abc\"", "interpolated string without holes");
    });

    harness.addTest("static calls name their class", []() {
        auto site = callAtEnd("Math::max(1, ");
        requireCall(site, CalleeKind::StaticMethod, "max", 1, "Math::max");
        require(site->receiverText == "Math", "receiver: " + site->receiverText);
    });

    harness.addTest("constructors: new, this(, super(", []() {
        requireCall(callAtEnd("Point p = new Point(1, "), CalleeKind::Constructor, "Point", 1, "new Point");
        requireCall(callAtEnd("new Box<Item>("), CalleeKind::Constructor, "Box", 0, "new Box<Item>");
        requireCall(callAtEnd("public constructor() : super(1, "), CalleeKind::SuperConstructor, "", 1, "super(");
        requireCall(callAtEnd("public constructor() { this("), CalleeKind::ThisConstructor, "", 0, "this(");
    });

    harness.addTest("declarations, keywords and annotations are not calls", []() {
        require(!callAtEnd("function f(int a, ").has_value(), "function declaration");
        require(!callAtEnd("public constructor(int a, ").has_value(), "constructor declaration");
        require(!callAtEnd("if (a, ").has_value(), "if (");
        require(!callAtEnd("@Range(1, ").has_value(), "annotation arguments");
        require(!callAtEnd("function <R> map(Function<T, R> f, ").has_value(), "a generic method declaration");
        require(!callAtEnd("public function <K extends Comparable<K>> sortedBy(").has_value(), ">> closing its <...>");
        requireCall(callAtEnd("if (x > f(1, "), CalleeKind::Function, "f", 1, "a call after a comparison");
        requireCall(callAtEnd("if (foo("), CalleeKind::Function, "foo", 0, "a call inside if (");
    });
}

} // namespace

void CallSiteScannerTestSuite::registerTests(LspTestHarness& harness) {
    registerArgumentCounting(harness);
    registerCallees(harness);
}

} // namespace mtype::lsp::test
