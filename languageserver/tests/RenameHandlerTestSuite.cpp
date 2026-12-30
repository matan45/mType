#include "RenameHandlerTestSuite.hpp"

#include <algorithm>
#include <memory>
#include <string>

#include "../src/DocumentManager.hpp"
#include "../src/handlers/RenameHandler.hpp"
#include "TestFixtures.hpp"

namespace mtype::lsp::test {

namespace {

// Helper: open two documents in one DocumentManager. Rename only
// consults documentManager_ (it walks getAllOpenUris) so a workspace
// index isn't needed for cross-file tests.
struct TwoFileFixture {
    std::unique_ptr<DocumentManager> docMgr;
};

TwoFileFixture makeTwoFileFixture(const std::string& uriA, const std::string& srcA,
                                    const std::string& uriB, const std::string& srcB) {
    TwoFileFixture f;
    f.docMgr = std::make_unique<DocumentManager>();
    f.docMgr->openDocument(uriA, srcA, 1);
    f.docMgr->openDocument(uriB, srcB, 1);
    f.docMgr->parseDocument(uriA);
    f.docMgr->parseDocument(uriB);
    return f;
}

// Count text edits across every URI in a workspace edit.
int totalEdits(const WorkspaceEdit& we) {
    int n = 0;
    for (const auto& [_, edits] : we.changes) n += static_cast<int>(edits.size());
    return n;
}

// Find the edits for one URI (returns empty if none).
const std::vector<TextEdit>* editsFor(const WorkspaceEdit& we, const std::string& uri) {
    auto it = we.changes.find(uri);
    if (it == we.changes.end()) return nullptr;
    return &it->second;
}

} // namespace

void RenameHandlerTestSuite::registerTests(LspTestHarness& harness) {

    // ---- Valid-rename cases ----

    harness.addTest("renames a local variable end-to-end", []() {
        const std::string src =
            "int count = 5;\n"
            "print(count);\n";
        auto docMgr = makeDocManager("file:///test.mt", src);
        RenameHandler handler(docMgr.get());

        auto prep = handler.prepareRename("file:///test.mt", {0, 4});
        require(prep.ok, "prepareRename should accept the local: " + prep.error);

        auto res = handler.rename("file:///test.mt", {0, 4}, "total");
        require(res.ok, "rename should succeed: " + res.error);
        require(totalEdits(res.edit) == 2,
            "expected 2 edits (decl + usage), got " + std::to_string(totalEdits(res.edit)));
        const auto* edits = editsFor(res.edit, "file:///test.mt");
        require(edits != nullptr, "expected edits for the test URI");
        for (const auto& e : *edits) {
            require(e.newText == "total", "edit text should be 'total'");
        }
    });

    harness.addTest("renames a top-level class in one file", []() {
        const std::string src =
            "class Foo {\n"
            "    public constructor() {}\n"
            "}\n"
            "Foo a;\n"
            "Foo b = new Foo();\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        auto res = handler.rename("file:///t.mt", {0, 6}, "Bar");
        require(res.ok, "rename should succeed: " + res.error);
        // 4 occurrences of Foo: declaration, type-annotation (line 3),
        // type-annotation (line 4), `new Foo` (line 4).
        require(totalEdits(res.edit) == 4,
            "expected 4 edits, got " + std::to_string(totalEdits(res.edit)));
    });

    harness.addTest("renames a class across two files", []() {
        const std::string srcA =
            "class Foo {\n"
            "    public constructor() {}\n"
            "}\n";
        const std::string srcB =
            "Foo x;\n"
            "Foo y = new Foo();\n";
        auto f = makeTwoFileFixture("file:///a.mt", srcA, "file:///b.mt", srcB);
        RenameHandler handler(f.docMgr.get());

        auto res = handler.rename("file:///a.mt", {0, 6}, "Bar");
        require(res.ok, "rename should succeed: " + res.error);
        require(editsFor(res.edit, "file:///a.mt") != nullptr,
            "expected edits in file A");
        require(editsFor(res.edit, "file:///b.mt") != nullptr,
            "expected edits in file B");
        // a.mt: declaration. b.mt: 3 usages (two type annotations + new).
        require(totalEdits(res.edit) >= 4,
            "expected >= 4 cross-file edits, got " + std::to_string(totalEdits(res.edit)));
    });

    harness.addTest("renames a top-level function", []() {
        const std::string src =
            "function greet(): int { return 1; }\n"
            "greet();\n"
            "greet();\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        auto res = handler.rename("file:///t.mt", {0, 9}, "salute");
        require(res.ok, "rename should succeed: " + res.error);
        require(totalEdits(res.edit) == 3,
            "expected 3 edits, got " + std::to_string(totalEdits(res.edit)));
    });

    harness.addTest("renames a method whose override is in a subclass (same file)", []() {
        // Both classes in the same file so ClassRegistry sees the
        // inheritance link without import resolution.
        const std::string src =
            "class Parent {\n"
            "    public function foo(): int { return 1; }\n"
            "}\n"
            "class Child extends Parent {\n"
            "    public function foo(): int { return 2; }\n"
            "}\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        // Cursor on `foo` in Parent (line 1, col 21 — inside "foo" which
        // starts at col 20 of "    public function foo(...)").
        auto res = handler.rename("file:///t.mt", {1, 21}, "bar");
        require(res.ok, "rename should succeed: " + res.error);
        // Both `foo` declarations should be renamed.
        require(totalEdits(res.edit) == 2,
            "expected 2 edits across override pair, got " + std::to_string(totalEdits(res.edit)));
    });

    // ---- Rejected-target cases ----

    harness.addTest("rejects rename when cursor is on a keyword", []() {
        const std::string src = "class Foo {}\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        auto prep = handler.prepareRename("file:///t.mt", {0, 1});
        require(!prep.ok, "prepareRename should reject keyword");
    });

    harness.addTest("rejects rename when cursor is on whitespace", []() {
        const std::string src = "int x = 1;\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        auto prep = handler.prepareRename("file:///t.mt", {0, 3});  // space
        require(!prep.ok, "prepareRename should reject whitespace cursor");
    });

    harness.addTest("rejects rename when cursor is on a numeric literal", []() {
        const std::string src = "int x = 42;\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        auto prep = handler.prepareRename("file:///t.mt", {0, 9});  // on '4'
        require(!prep.ok, "prepareRename should reject numeric literal");
    });

    harness.addTest("rejects rename when cursor is on a string literal", []() {
        const std::string src = "string s = \"hello\";\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        auto prep = handler.prepareRename("file:///t.mt", {0, 13});  // inside "hello"
        require(!prep.ok, "prepareRename should reject string literal");
    });

    harness.addTest("rejects rename when new name is invalid", []() {
        const std::string src = "int x = 1;\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        auto res = handler.rename("file:///t.mt", {0, 4}, "123foo");
        require(!res.ok, "rename should reject invalid identifier");
    });

    harness.addTest("rejects rename when new name is reserved", []() {
        const std::string src = "int x = 1;\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        auto res = handler.rename("file:///t.mt", {0, 4}, "class");
        require(!res.ok, "rename should reject reserved keyword as new name");
    });

    harness.addTest("rejects rename when new name is empty", []() {
        const std::string src = "int x = 1;\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        auto res = handler.rename("file:///t.mt", {0, 4}, "");
        require(!res.ok, "rename should reject empty new name");
    });

    harness.addTest("renames a member and leaves that of an unrelated class", []() {
        // Two unrelated classes both declare a method `foo`. MYT-756: each
        // occurrence is decided by the class it belongs to.
        const std::string src =
            "class A {\n"
            "    public function foo(): int { return 1; }\n"
            "}\n"
            "class B {\n"
            "    public function foo(): int { return 2; }\n"
            "}\n";
        auto f = makeTwoFileFixture("file:///t.mt", src, "file:///dummy.mt", "");
        RenameHandler handler(f.docMgr.get());

        auto res = handler.rename("file:///t.mt", {1, 21}, "bar");
        require(res.ok, "rename should succeed: " + res.error);
        const auto* edits = editsFor(res.edit, "file:///t.mt");
        require(edits && edits->size() == 1 && edits->front().range.start.line == 1, "only the foo of A");
    });

    harness.addTest("renames a top-level name and leaves a class member of that name", []() {
        // Reviewer scenario for MYT-297 follow-up: a top-level
        // function `size` plus an unrelated class method `Box.size`.
        // MYT-756: each is renamed without the other.
        const std::string src =
            "class Box {\n"
            "    public function size(): int { return 1; }\n"
            "}\n"
            "function size(): int { return 2; }\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        // Cursor on the top-level `function size` (line 3, col 9 — the
        // `s` of `size`).
        auto resTop = handler.rename("file:///t.mt", {3, 9}, "length");
        require(resTop.ok, "rename should succeed: " + resTop.error);
        const auto* topEdits = editsFor(resTop.edit, "file:///t.mt");
        require(topEdits && topEdits->size() == 1 && topEdits->front().range.start.line == 3, "only the function");

        // Cursor on the class method `size` (line 1, col 21 — the `s`
        // of `size` after `public function `).
        auto resMember = handler.rename("file:///t.mt", {1, 21}, "length");
        require(resMember.ok, "rename should succeed: " + resMember.error);
        const auto* memberEdits = editsFor(resMember.edit, "file:///t.mt");
        require(memberEdits && memberEdits->size() == 1 && memberEdits->front().range.start.line == 1, "only the method");
    });

    // ---- No-false-positive (canary) cases ----

    harness.addTest("does not modify a comment containing the old name", []() {
        // Comments are dropped by the lexer entirely, so they never
        // produce IDENTIFIER tokens and cannot appear in edits — this
        // test guards against the day someone changes that.
        const std::string src =
            "// count is the running total\n"
            "int count = 1;\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        auto res = handler.rename("file:///t.mt", {1, 4}, "total");
        require(res.ok, "rename should succeed: " + res.error);
        const auto* edits = editsFor(res.edit, "file:///t.mt");
        require(edits != nullptr, "expected edits for the test URI");
        for (const auto& e : *edits) {
            require(e.range.start.line != 0,
                "edit must not touch the comment on line 0");
        }
    });

    harness.addTest("does not modify a string literal containing the old name", []() {
        const std::string src =
            "string s = \"count me in\";\n"
            "int count = 1;\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        auto res = handler.rename("file:///t.mt", {1, 4}, "total");
        require(res.ok, "rename should succeed: " + res.error);
        const auto* edits = editsFor(res.edit, "file:///t.mt");
        require(edits != nullptr, "expected edits for the test URI");
        for (const auto& e : *edits) {
            require(e.range.start.line != 0,
                "edit must not touch the string literal on line 0");
        }
    });

    harness.addTest("substring boundary: renames 'count' without touching 'counter'", []() {
        const std::string src =
            "int count = 1;\n"
            "int counter = 2;\n"
            "count = 5;\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        // Cursor on `count` (line 0). `counter` is a separately-declared
        // local, which would trip the local-ambiguity guard — but the
        // guard counts identifier-after-type-token decls of the SAME
        // name only, so the two distinct names should both pass.
        auto res = handler.rename("file:///t.mt", {0, 4}, "total");
        require(res.ok, "rename should succeed: " + res.error);
        const auto* edits = editsFor(res.edit, "file:///t.mt");
        require(edits != nullptr, "expected edits for the test URI");
        // Verify no edit overlaps `counter` (which starts at line 1
        // col 4 and has length 7).
        for (const auto& e : *edits) {
            bool overlapsCounter =
                e.range.start.line == 1 &&
                e.range.start.character == 4;
            require(!overlapsCounter,
                "edit must not touch 'counter' on line 1");
        }
    });

    harness.addTest("renames one of two locals of the same name in one file", []() {
        const std::string src =
            "function f(): void { int x = 1; }\n"
            "function g(): void { int x = 2; }\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        // Cursor on the first `x` (col 25 of the line "function f(): void
        // { int x = 1; }"). MYT-756: the other one is in another scope.
        auto res = handler.rename("file:///t.mt", {0, 25}, "y");
        require(res.ok, "rename should succeed: " + res.error);
        const auto* edits = editsFor(res.edit, "file:///t.mt");
        require(edits && edits->size() == 1 && edits->front().range.start.line == 0, "only the x of f");
    });

    harness.addTest("renames a class and leaves that of another program", []() {
        const std::string srcA =
            "class Foo {\n"
            "    public constructor() {}\n"
            "}\n";
        const std::string srcB =
            "class Foo {\n"
            "    public constructor() {}\n"
            "}\n";
        auto f = makeTwoFileFixture("file:///a.mt", srcA, "file:///b.mt", srcB);
        RenameHandler handler(f.docMgr.get());

        auto res = handler.rename("file:///a.mt", {0, 6}, "Bar");
        require(res.ok, "rename should succeed: " + res.error);
        // MYT-756: no program has both files, so they are two classes.
        require(totalEdits(res.edit) == 1 && editsFor(res.edit, "file:///a.mt"), "only the Foo of a.mt");
    });

    harness.addTest("renamed range matches identifier length exactly", []() {
        const std::string src = "int abc = 10;\nprint(abc);\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        auto res = handler.rename("file:///t.mt", {0, 4}, "xyz");
        require(res.ok, "rename should succeed: " + res.error);
        const auto* edits = editsFor(res.edit, "file:///t.mt");
        require(edits != nullptr, "expected edits for the test URI");
        for (const auto& e : *edits) {
            int len = e.range.end.character - e.range.start.character;
            require(len == 3,
                "range length must equal old identifier length, got " + std::to_string(len));
        }
    });

    harness.addTest("no-op when newName equals oldName", []() {
        const std::string src = "int x = 1;\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        auto res = handler.rename("file:///t.mt", {0, 4}, "x");
        require(res.ok, "no-op rename should succeed");
        require(totalEdits(res.edit) == 0, "no-op rename should produce zero edits");
    });

    harness.addTest("returns empty for unknown URI", []() {
        auto docMgr = makeDocManager("file:///t.mt", "int x = 1;\n");
        RenameHandler handler(docMgr.get());

        auto prep = handler.prepareRename("file:///unknown.mt", {0, 0});
        require(!prep.ok, "prepareRename should reject unknown URI");
    });

    // MYT-496 — `extends Box<Int>` names class Box: the override set must
    // be built from base names (TypeHierarchy::parentOf), in both directions.
    harness.addTest("MYT-496 renames a method overridden through a generic parent", []() {
        const std::string src =
            "class Box<T> {\n"                                  // 0
            "    public function get(): int { return 1; }\n"    // 1
            "}\n"                                               // 2
            "class IntBox extends Box<Int> {\n"                 // 3
            "    public function get(): int { return 2; }\n"    // 4
            "}\n";                                              // 5
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        auto res = handler.rename("file:///t.mt", {1, 21}, "fetch");
        require(res.ok, "rename from Box.get should reach the IntBox override: " + res.error);
        require(totalEdits(res.edit) == 2,
            "expected both get declarations renamed, got " + std::to_string(totalEdits(res.edit)));
    });

    harness.addTest("MYT-496 rename from the generic subclass reaches the parent", []() {
        const std::string src =
            "class Box<T> {\n"                                  // 0
            "    public function get(): int { return 1; }\n"    // 1
            "}\n"                                               // 2
            "class IntBox extends Box<Int> {\n"                 // 3
            "    public function get(): int { return 2; }\n"    // 4
            "}\n";                                              // 5
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        auto res = handler.rename("file:///t.mt", {4, 21}, "fetch");
        require(res.ok, "rename from IntBox.get should reach Box.get: " + res.error);
        require(totalEdits(res.edit) == 2,
            "expected both get declarations renamed, got " + std::to_string(totalEdits(res.edit)));
    });

    // MYT-497 — a bare field read and a field write now resolve to the field
    // (go-to-definition), so F2 on either is the same member rename as F2 on
    // the declaration.
    harness.addTest("MYT-497 rename from a bare field or a field write matches the declaration", []() {
        const std::string src =
            "class Engine {\n"                                  // 0
            "    public function start(int power): void {}\n"   // 1
            "}\n"                                               // 2
            "class Holder<T> {\n"                               // 3
            "    protected T engine;\n"                         // 4 ('engine' 16-21)
            "}\n"                                               // 5
            "class Car extends Holder<Engine> {\n"              // 6
            "    public function go(): void {\n"                // 7
            "        engine.start(1);\n"                        // 8 ('engine' 8-13)
            "        this.engine = new Engine();\n"             // 9 ('engine' 13-18)
            "    }\n"                                           // 10
            "}\n";                                              // 11
        auto docMgr = makeDocManager("file:///t.mt", src);
        RenameHandler handler(docMgr.get());

        for (const Position at : {Position{4, 18}, Position{8, 10}, Position{9, 15}}) {
            auto res = handler.rename("file:///t.mt", at, "motor");
            const std::string where = std::to_string(at.line) + ":" + std::to_string(at.character);
            require(res.ok, "rename from " + where + " should succeed: " + res.error);
            require(totalEdits(res.edit) == 3,
                "rename from " + where + ": declaration + bare read + write, got "
                    + std::to_string(totalEdits(res.edit)));
        }
    });

    // ---- MYT-535: a lexer error stops the token list occurrences come from ----

    harness.addTest("MYT-535 rejects rename in a file with a lexer error", []() {
        const std::string src =
            "int count = 5;\n"
            "print(count);\n";
        auto docMgr = makeDocManager("file:///test.mt", src);
        docMgr->updateDocument("file:///test.mt", src + ")\nprint(count);\n", 2);
        RenameHandler handler(docMgr.get());

        auto prep = handler.prepareRename("file:///test.mt", {0, 4});
        require(!prep.ok, "prepareRename must refuse: the count below the ) would be missed");
        auto res = handler.rename("file:///test.mt", {0, 4}, "total");
        require(!res.ok, "rename must refuse: the count below the ) would be missed");
    });

    harness.addTest("MYT-535 rejects a cross-file rename when another file hides an occurrence", []() {
        const std::string srcA =
            "class Foo {\n"
            "    public constructor() {}\n"
            "}\n";
        const std::string srcB =
            "Foo x;\n"
            "Foo y = new Foo();\n";
        auto f = makeTwoFileFixture("file:///a.mt", srcA, "file:///b.mt", srcB);
        f.docMgr->updateDocument("file:///b.mt", "Foo x;\n)\nFoo y = new Foo();\n", 2);
        RenameHandler handler(f.docMgr.get());

        auto res = handler.rename("file:///a.mt", {0, 6}, "Bar");
        require(!res.ok, "b.mt's Foo below the ) would be left behind");
        require(res.error.find("b.mt") != std::string::npos,
            "the error names the broken file: " + res.error);
    });

    harness.addTest("MYT-535 a broken file that never mentions the name doesn't block a rename", []() {
        const std::string srcA =
            "class Foo {\n"
            "    public constructor() {}\n"
            "}\n"
            "Foo a = new Foo();\n";
        auto f = makeTwoFileFixture("file:///a.mt", srcA, "file:///b.mt", "int z = 1;\n");
        f.docMgr->updateDocument("file:///b.mt", "int z = 1;\n)\n", 2);
        RenameHandler handler(f.docMgr.get());

        auto res = handler.rename("file:///a.mt", {0, 6}, "Bar");
        require(res.ok, "b.mt has no Foo to miss: " + res.error);
        require(editsFor(res.edit, "file:///b.mt") == nullptr, "no edits in b.mt");
        require(totalEdits(res.edit) == 3,
            "the declaration and both uses in a.mt, got " + std::to_string(totalEdits(res.edit)));
    });

    harness.addTest("MYT-749 renames a class in the type of an array whose elements may be null", []() {
        auto docMgr = makeDocManager("file:///test.mt",
            "class Foo { }\n"
            "class Box<T> { public T item; public constructor(T item) { this.item = item; } }\n"
            "Foo?[] a = new Foo?[2];\n"
            "Object o = a;\n"
            "Foo?[] b = (Foo?[]) o;\n"
            "Box<Foo?[]> box = new Box<Foo?[]>(b);\n");
        RenameHandler handler(docMgr.get());

        auto res = handler.rename("file:///test.mt", {0, 7}, "Bar");
        require(res.ok, "rename should succeed: " + res.error);
        require(totalEdits(res.edit) == 7,
            "the declaration and six uses, got " + std::to_string(totalEdits(res.edit)));
    });

    registerMyt756RenameHandlerTests(harness);
    registerProgramRenameHandlerTests(harness);
    registerConflictRenameHandlerTests(harness);
}

} // namespace mtype::lsp::test
