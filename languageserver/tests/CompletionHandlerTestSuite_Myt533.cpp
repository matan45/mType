// MYT-533 — completion follow-ups from MYT-428, registered into
// CompletionHandlerTestSuite (split out: that file is past 1,800 lines):
//   1. receivers typed by a type parameter erase to its bound (else Object);
//   2. nothing completes inside a string literal or a comment;
//   3. completionItem/resolve documents an item from the environment it was
//      listed from (the overlay while the text doesn't parse);
//   4. general completion (identifiers, `extends` / `implements`, `@`) sees
//      the current text's declarations, user annotations included.

#include "CompletionHandlerTestSuite.hpp"

#include "../src/handlers/CompletionHandler.hpp"
#include "../src/DocumentManager.hpp"
#include "../src/utils/LSPTypes.hpp"
#include "../src/utils/UriUtils.hpp"
#include "CompletionTestHelpers.hpp"
#include "TempDir.hpp"
#include "TestFixtures.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

bool isGeneralList(const std::vector<CompletionItem>& items) {
    return hasItemWithLabel(items, "class");
}

// =====================================================================
// 1. Type-parameter receivers. The compiler dispatches a call on a `T`
//    receiver by name at runtime; a bounded `T` reaches its bound's
//    members, an unbounded one Object's (probed under JIT and --no-jit).
// =====================================================================

const char* kFruitClasses =
    "class Fruit {\n"
    "    public function crunch(): void {}\n"
    "}\n"
    "class Apple extends Fruit {\n"
    "    public function peel(): void {}\n"
    "}\n";

// Fruit/Apple, then a `Bag<T extends Fruit>` whose m() body is `body`.
std::string bagWith(const std::string& body) {
    return std::string(kFruitClasses) +
        "class Bag<T extends Fruit> {\n"
        "    public T item;\n"
        "    public function get(): T { return this.item; }\n"
        "    public function m(): void {\n"
        "        " + body + "\n"
        "    }\n"
        "}\n";
}

void registerTypeParameterTests(LspTestHarness& harness) {

    harness.addTest("MYT-533 a bounded T field lists the bound's members mid-edit", []() {
        auto items = completeAfterEdit("file:///test/tp_bounded.mt",
            bagWith("item.crunch();"), bagWith("item.|"));
        require(hasItemWithLabel(items, "crunch"), "T extends Fruit: Fruit's crunch() expected");
        require(hasItemWithLabel(items, "toString"), "Fruit inherits Object's toString()");
        require(!hasItemWithLabel(items, "peel"), "Apple's peel() is not on the bound");
        require(!isGeneralList(items), "a member list, not the general list");
    });

    harness.addTest("MYT-533 a bounded T field completes in a document that parses", []() {
        const auto source = withCaret(bagWith("item.|crunch();"));
        auto items = completeAt("file:///test/tp_bounded_parsed.mt", source.text, source.caret);
        require(hasItemWithLabel(items, "crunch") && !isGeneralList(items),
            "the parsed document's T item lists Fruit's members");
    });

    harness.addTest("MYT-533 an unbounded T lists Object's members", []() {
        const std::string box =
            "class Box<T> {\n"
            "    public T v;\n"
            "    public function m(): void {\n"
            "        %BODY%\n"
            "    }\n"
            "}\n";
        auto with = [&](const std::string& body) {
            std::string s = std::string(kFruitClasses) + box;
            s.replace(s.find("%BODY%"), 6, body);
            return s;
        };
        auto items = completeAfterEdit("file:///test/tp_unbounded.mt", with("v.toString();"), with("v.|"));
        for (const char* member : {"toString", "equals", "hashCode", "getClass"}) {
            require(hasItemWithLabel(items, member), std::string("Object's ") + member + "() expected");
        }
        require(!hasItemWithLabel(items, "crunch"), "an unbounded T is not a Fruit");
        require(!isGeneralList(items), "a member list, not the general list");
    });

    harness.addTest("MYT-533 a nullable T? receiver erases to its bound", []() {
        const std::string bag =
            "class Bag<T extends Fruit> {\n"
            "    public T? spare;\n"
            "    public function m(): void {\n"
            "        %BODY%\n"
            "    }\n"
            "}\n";
        auto with = [&](const std::string& body) {
            std::string s = std::string(kFruitClasses) + bag;
            s.replace(s.find("%BODY%"), 6, body);
            return s;
        };
        auto items = completeAfterEdit("file:///test/tp_nullable.mt", with("spare.crunch();"), with("spare.|"));
        require(hasItemWithLabel(items, "crunch") && !isGeneralList(items), "T? spare is a Fruit?");
    });

    harness.addTest("MYT-533 a method-level bound erases a parameter", []() {
        auto with = [](const std::string& body) {
            return std::string(kFruitClasses) +
                "class Util {\n"
                "    public function <U extends Fruit> f(U u): void {\n"
                "        " + body + "\n"
                "    }\n"
                "}\n";
        };
        auto items = completeAfterEdit("file:///test/tp_method.mt", with("u.crunch();"), with("u.|"));
        require(hasItemWithLabel(items, "crunch") && !isGeneralList(items), "U extends Fruit: crunch() expected");
    });

    harness.addTest("MYT-740 a T with several bounds lists the members of each once", []() {
        const std::string before =
            "interface Named { function name(): string; function id(): int; }\n"
            "interface Sized { function size(): int; function id(): int; }\n"
            "class Bag<T extends Named, T extends Sized> {\n"
            "    public function m(T item): void {\n"
            "        ";
        const std::string after = "\n    }\n}\n";
        const auto parsed = withCaret(before + "item.|name();" + after);
        for (const auto& items : {
                 completeAfterEdit("file:///test/tp_bounds.mt", before + "item.name();" + after,
                                   before + "item.|" + after),
                 completeAt("file:///test/tp_bounds_parsed.mt", parsed.text, parsed.caret)}) {
            require(hasItemWithLabel(items, "name") && hasItemWithLabel(items, "size"), "both bounds' methods expected");
            require(!isGeneralList(items), "a member list, not the general list");
            for (const char* once : {"id", "toString"}) {
                const auto count = std::count_if(items.begin(), items.end(),
                                                 [once](const CompletionItem& item) { return item.label == once; });
                require(count == 1, std::string(once) + " listed " + std::to_string(count) + " times");
            }
        }
    });

    harness.addTest("MYT-533 a free function's bound erases a parameter", []() {
        auto with = [](const std::string& body) {
            return std::string(kFruitClasses) +
                "function <T extends Fruit> g(T t): void {\n"
                "    " + body + "\n"
                "}\n";
        };
        auto items = completeAfterEdit("file:///test/tp_function.mt", with("t.crunch();"), with("t.|"));
        require(hasItemWithLabel(items, "crunch") && !isGeneralList(items), "T extends Fruit: crunch() expected");
    });

    harness.addTest("MYT-533 an interface bound walks its extended interfaces", []() {
        auto with = [](const std::string& body) {
            return std::string(
                "interface Named {\n"
                "    function getName(): string;\n"
                "}\n"
                "interface Identified extends Named {\n"
                "    function getId(): int;\n"
                "}\n"
                "class Registry<T extends Identified> {\n"
                "    public T entry;\n"
                "    public function m(): void {\n"
                "        ") + body + "\n"
                "    }\n"
                "}\n";
        };
        auto items = completeAfterEdit("file:///test/tp_interface.mt", with("entry.getId();"), with("entry.|"));
        require(hasItemWithLabel(items, "getId") && hasItemWithLabel(items, "getName"),
            "T extends Identified: getId() and the inherited getName()");
        require(!isGeneralList(items), "a member list, not the general list");
    });

    harness.addTest("MYT-533 a self-referential bound lists the interface's members", []() {
        auto with = [](const std::string& body) {
            return std::string(
                "interface Comparable<T> {\n"
                "    function compareTo(T other): int;\n"
                "}\n"
                "class Sorter<T extends Comparable<T>> {\n"
                "    public T current;\n"
                "    public function m(): void {\n"
                "        ") + body + "\n"
                "    }\n"
                "}\n";
        };
        auto items = completeAfterEdit("file:///test/tp_self.mt",
            with("current.compareTo(current);"), with("current.|"));
        require(hasItemWithLabel(items, "compareTo") && !isGeneralList(items),
            "T extends Comparable<T>: compareTo() expected");
    });

    harness.addTest("MYT-533 chains through a T field and a T-returning method", []() {
        auto viaField = completeAfterEdit("file:///test/tp_chain_field.mt",
            bagWith("this.item.crunch();"), bagWith("this.item.|"));
        require(hasItemWithLabel(viaField, "crunch") && !isGeneralList(viaField), "this.item is a Fruit");

        auto viaCall = completeAfterEdit("file:///test/tp_chain_call.mt",
            bagWith("this.get().crunch();"), bagWith("this.get().|"));
        require(hasItemWithLabel(viaCall, "crunch") && !isGeneralList(viaCall), "this.get() returns a Fruit");
    });

    harness.addTest("MYT-533 a class named T in script code keeps its own members", []() {
        const std::string head = std::string(kFruitClasses) +
            "class T {\n"
            "    public function tee(): void {}\n"
            "}\n"
            "class Bag<T extends Fruit> {\n"
            "    public T item;\n"
            "}\n"
            "T t = new T();\n";
        auto items = completeAfterEdit("file:///test/tp_class_t.mt", head + "t.tee();\n", head + "t.|\n");
        require(hasItemWithLabel(items, "tee"), "below Bag, T is the class T");
        require(!hasItemWithLabel(items, "crunch"), "Bag's type parameter is not in scope here");
    });

    harness.addTest("MYT-533 a substituted receiver is not erased", []() {
        const std::string head = bagWith("item.crunch();") + "Bag<Apple> b = new Bag<Apple>();\n";
        auto items = completeAfterEdit("file:///test/tp_substituted.mt", head + "b.item.crunch();\n", head + "b.item.|\n");
        require(hasItemWithLabel(items, "peel") && hasItemWithLabel(items, "crunch"),
            "Bag<Apple>'s item is an Apple, not the bound Fruit");
    });

    harness.addTest("MYT-533 the line-text fallback erases a T receiver too", []() {
        // A parse error above the caret defeats every CompletionParse variant
        // (CutAndClose keeps it), so the document's last good AST answers
        // through the line-text path. A lexer error does the same since
        // MYT-535 (CompletionHandlerTestSuite_Myt535.cpp).
        auto items = completeAfterEdit("file:///test/tp_text_path.mt",
            bagWith("item.crunch();"), bagWith("int = ;\n        item.|"));
        require(hasItemWithLabel(items, "crunch") && !isGeneralList(items),
            "the text path's T item lists Fruit's members");
    });
}

// =====================================================================
// 2. A `.` (or `@`, or any trigger) inside a string literal or a comment
//    completes nothing; an interpolation hole is code.
// =====================================================================

const std::string kDogSource =
    "class Dog {\n"
    "    public function bark(): void {}\n"
    "}\n"
    "Dog d = new Dog();\n";

// The document parsed with d.bark(), then the user typed `tailMarked`.
std::vector<CompletionItem> completeDogTail(const std::string& uri, const std::string& tailMarked) {
    return completeAfterEdit(uri, kDogSource + "d.bark();\n", kDogSource + tailMarked);
}

void registerStringAndCommentTests(LspTestHarness& harness) {

    harness.addTest("MYT-533 a . inside a string literal lists nothing", []() {
        require(completeDogTail("file:///test/sc_string.mt", "string s = \"d.|\";\n").empty(),
            "\"d.|\" is inside a string");
        require(completeDogTail("file:///test/sc_string_open.mt", "string s = \"d.|\n").empty(),
            "an unterminated \"d.| on the caret's line is still a string");
    });

    harness.addTest("MYT-533 an escaped quote keeps the caret in the string", []() {
        require(completeDogTail("file:///test/sc_escaped.mt", "string s = \"a\\\" d.|\";\n").empty(),
            "\\\" does not close the literal");
    });

    harness.addTest("MYT-533 // inside a string is not a comment", []() {
        require(completeDogTail("file:///test/sc_url.mt", "string u = \"http://d.|\";\n").empty(),
            "\"http://d.|\" is a string");
        auto items = completeDogTail("file:///test/sc_url_after.mt", "string u = \"http://x\"; d.|\n");
        require(hasItemWithLabel(items, "bark"), "code after the string completes");
    });

    harness.addTest("MYT-533 a . inside a comment lists nothing", []() {
        require(completeDogTail("file:///test/sc_line.mt", "// d.|\n").empty(), "// d.| is a comment");
        require(completeDogTail("file:///test/sc_trailing.mt", "d.bark(); // d.|\n").empty(),
            "a trailing comment is a comment");
        require(completeDogTail("file:///test/sc_block_open.mt", "/* d.|\n").empty(),
            "an unterminated block comment is a comment");
        require(completeDogTail("file:///test/sc_block_multi.mt", "/*\n   d.|\n*/\n").empty(),
            "inside a multi-line block comment");
    });

    harness.addTest("MYT-533 code after a closed comment or string completes", []() {
        require(hasItemWithLabel(completeDogTail("file:///test/sc_after_block.mt", "/* x */ d.|\n"), "bark"),
            "after `/* x */` is code");
        require(hasItemWithLabel(completeDogTail("file:///test/sc_after_string.mt", "string s = \"a\"; d.|\n"),
                                 "bark"),
            "after a closed string is code");
    });

    harness.addTest("MYT-533 a stray quote above does not silence completion below", []() {
        // The text no longer lexes (the string never closes), so no
        // CompletionParse variant places the caret; the general list must
        // still answer below the stray quote.
        auto items = completeAfterEdit("file:///test/sc_stray.mt",
            kDogSource + "d.bark();\n", "string s = \"oops\n" + kDogSource + "Do|\n");
        require(hasItemWithLabel(items, "Dog"), "an unterminated string from an earlier line counts as code");
    });

    harness.addTest("MYT-533 a caret inside a real multi-line string lists nothing", []() {
        require(completeDogTail("file:///test/sc_multiline.mt", "string s = \"first\nd.|\nlast\";\n").empty(),
            "the literal opened above closes below: still a string");
    });

    harness.addTest("MYT-533 an interpolation hole completes, its text does not", []() {
        require(hasItemWithLabel(completeDogTail("file:///test/sc_hole.mt", "string s = $\"{d.|}\";\n"), "bark"),
            "$\"{d.|}\" is code");
        require(completeDogTail("file:///test/sc_interp_text.mt", "string s = $\"t d.|\";\n").empty(),
            "the text of $\"...\" is a string");
        require(completeDogTail("file:///test/sc_escaped_brace.mt", "string s = $\"\\{d.|\";\n").empty(),
            "\\{ opens no hole");
    });

    harness.addTest("MYT-533 annotations and the general list stay out of strings and comments", []() {
        require(completeDogTail("file:///test/sc_at_comment.mt", "// @Ov|\n").empty(),
            "no annotations inside a comment");
        require(completeDogTail("file:///test/sc_at_string.mt", "string s = \"user@Ov|\";\n").empty(),
            "no annotations inside a string");
        require(completeDogTail("file:///test/sc_empty_string.mt", "string s = \"|\";\n").empty(),
            "no general list inside a string");
    });

    harness.addTest("MYT-533 import paths still complete inside their string", []() {
        TempDir dir;
        dir.createFile("Foo.mt", "class Foo {}\n");
        const std::string src = "import { Foo } from \"./\";\n";
        dir.createFile("main.mt", src);
        const std::string uri = UriUtils::filePathToUri((fs::path(dir.path()) / "main.mt").string());
        DocumentManager docMgr;
        docMgr.openDocument(uri, src, 1);
        CompletionHandler handler(&docMgr);
        auto items = handler.handleCompletion(uri, {0, 23});  // `"./|"`
        require(std::any_of(items.begin(), items.end(),
                    [](const CompletionItem& item) { return item.label.find("Foo") != std::string::npos; }),
            "\"./|\" in an import lists Foo.mt");
    });

    harness.addTest("MYT-533 an import string with no path match lists nothing else", []() {
        // No project config, so no `@pkg` aliases: path completion is empty,
        // and `"@` must not fall through to the annotation list.
        auto items = completeMarked("file:///test/sc_import_alias.mt", "import { Foo } from \"@|\";\n");
        require(!hasItemWithLabel(items, "Override") && !isGeneralList(items),
            "an import string never lists annotations or the general list");
    });
}

// =====================================================================
// 3. completionItem/resolve documents an item from the environment it was
//    listed from — the overlay while the text doesn't parse.
// =====================================================================

const std::string kDogBark =
    "class Dog {\n"
    "    public function bark(): void {}\n"
    "}\n";
const std::string kDogBarkFetch =
    "class Dog {\n"
    "    public function bark(): void {}\n"
    "    public function fetch(): void {}\n"
    "}\n";

void registerResolveTests(LspTestHarness& harness) {

    harness.addTest("MYT-533 resolve documents a member that exists only in the current text", []() {
        const std::string uri = "file:///test/rs_overlay_member.mt";
        const auto broken = withCaret(kDogBarkFetch + "Dog d = new Dog();\nd.|\n");
        auto docMgr = makeDocManager(uri, kDogBark + "Dog d = new Dog();\nd.bark();\n");
        require(docMgr->updateDocument(uri, broken.text, 2) == UpdateResult::Applied, "edit applies");
        CompletionHandler handler(docMgr.get());
        const auto items = handler.handleCompletion(uri, broken.caret);
        const auto* fetch = findItemWithLabel(items, "fetch");
        require(fetch != nullptr, "precondition: the current text's fetch() is listed");
        const auto resolved = handler.resolveCompletion(*fetch);
        require(resolved.documentation && resolved.documentation->find("Dog.fetch(") != std::string::npos,
            "resolve should document fetch() from the overlay");
    });

    harness.addTest("MYT-533 resolve shows the current signature, not the last good one", []() {
        const std::string uri = "file:///test/rs_signature.mt";
        const std::string oldDog =
            "class Dog {\n"
            "    public function bark(int times): void {}\n"
            "}\n";
        const std::string newDog =
            "class Dog {\n"
            "    public function bark(string sound): void {}\n"
            "}\n";
        const auto broken = withCaret(newDog + "Dog d = new Dog();\nd.|\n");
        auto docMgr = makeDocManager(uri, oldDog + "Dog d = new Dog();\nd.bark(1);\n");
        require(docMgr->updateDocument(uri, broken.text, 2) == UpdateResult::Applied, "edit applies");
        CompletionHandler handler(docMgr.get());
        const auto items = handler.handleCompletion(uri, broken.caret);
        const auto* bark = findItemWithLabel(items, "bark");
        require(bark != nullptr && bark->detail && bark->detail->find("sound") != std::string::npos,
            "precondition: the listed bark() is the current one");
        const auto resolved = handler.resolveCompletion(*bark);
        require(resolved.documentation && resolved.documentation->find(*bark->detail) != std::string::npos,
            "resolve should document the listed signature, got: " + resolved.documentation.value_or("<none>"));
        require(resolved.documentation->find("times") == std::string::npos,
            "the last good parse's bark(int times) must not be documented");
    });

    harness.addTest("MYT-533 resolve adds nothing once the overlay was replaced", []() {
        // bark() exists in the last good parse too, with another signature:
        // falling back to it would document the wrong one.
        const std::string uri = "file:///test/rs_replaced.mt";
        const std::string broken =
            "class Dog {\n"
            "    public function bark(string sound): void {}\n"
            "}\n"
            "Dog d = new Dog();\n"
            "d.\n";                                                   // line 4: `d.`
        auto docMgr = makeDocManager(uri,
            "class Dog {\n"
            "    public function bark(int times): void {}\n"
            "}\n"
            "Dog d = new Dog();\n"
            "d.bark(1);\n");
        require(docMgr->updateDocument(uri, broken, 2) == UpdateResult::Applied, "edit applies");
        CompletionHandler handler(docMgr.get());
        const auto items = handler.handleCompletion(uri, {4, 2});
        const auto* bark = findItemWithLabel(items, "bark");
        require(bark != nullptr && bark->detail && bark->detail->find("sound") != std::string::npos,
            "precondition: the current bark(string sound) is listed");
        const CompletionItem stale = *bark;

        handler.handleCompletion(uri, {3, 0});  // another caret: the overlay is replaced
        const auto resolved = handler.resolveCompletion(stale);
        require(!resolved.documentation.has_value(),
            "a replaced overlay must not be documented from the last good parse, got: "
                + resolved.documentation.value_or(""));
    });
}

// =====================================================================
// 4. General completion from the current text: identifiers, `extends`,
//    `implements` and `@`, user annotations included.
// =====================================================================

void registerCurrentTextTests(LspTestHarness& harness) {

    harness.addTest("MYT-533 identifier completion offers and resolves a function only in the current text", []() {
        const std::string uri = "file:///test/ct_function.mt";
        const auto broken = withCaret(
            "function fresh(string s): void {}\n"
            "function main(): void {\n"
            "    fre|\n"
            "}\n");
        auto docMgr = makeDocManager(uri, "function main(): void {\n}\n");
        require(docMgr->updateDocument(uri, broken.text, 2) == UpdateResult::Applied, "edit applies");
        CompletionHandler handler(docMgr.get());
        const auto items = handler.handleCompletion(uri, broken.caret);
        const auto* fresh = findItemWithLabel(items, "fresh");
        require(fresh != nullptr, "fresh() is declared in the current text");
        const auto resolved = handler.resolveCompletion(*fresh);
        require(resolved.documentation && resolved.documentation->find("fresh(") != std::string::npos,
            "resolve should document fresh() from the current text");
    });

    harness.addTest("MYT-533 extends offers a class declared only in the current text", []() {
        auto items = completeAfterEdit("file:///test/ct_extends.mt",
            "class A {}\n", "class A {}\nclass Fresh {}\nclass B extends |\n");
        require(hasItemWithLabel(items, "Fresh"), "Fresh is declared in the current text");
        require(hasItemWithLabel(items, "A"), "A is still offered");
    });

    harness.addTest("MYT-533 implements offers an interface declared only in the current text", []() {
        auto items = completeAfterEdit("file:///test/ct_implements.mt",
            "class A {}\n",
            "interface Fresh {\n"
            "    function f(): void;\n"
            "}\n"
            "class B implements |\n");
        require(hasItemWithLabel(items, "Fresh"), "Fresh is declared in the current text");
    });

    harness.addTest("MYT-533 extends in a document that never parsed", []() {
        auto items = completeMarked("file:///test/ct_extends_never.mt", "class Fresh {}\nclass B extends |");
        require(hasItemWithLabel(items, "Fresh"), "Fresh above the caret is offered");
    });

    harness.addTest("MYT-533 extends while editing a header that has a body", []() {
        auto items = completeMarked("file:///test/ct_extends_body.mt",
            "class Fresh {}\nclass B extends | {\n}\n");
        require(hasItemWithLabel(items, "Fresh"), "the text above the caret line still parses");
    });

    harness.addTest("MYT-533 @ offers a user annotation after a good parse", []() {
        const std::string src = "annotation Marker { }\n@Marker\nclass A {}\n";
        auto docMgr = makeDocManager("file:///test/an_good.mt", src);
        require(docMgr->getDocument("file:///test/an_good.mt")->lastParseSucceeded, "precondition: parses");
        CompletionHandler handler(docMgr.get());
        auto items = handler.handleCompletion("file:///test/an_good.mt", {1, 1});  // `@|Marker`
        require(hasItemWithLabel(items, "Marker"), "the declared annotation Marker is offered");
        require(hasItemWithLabel(items, "Override"), "the built-ins still are");
        require(countLabel(items, "Override") == 1 && countLabel(items, "Marker") == 1,
            "no annotation is listed twice");
    });

    harness.addTest("MYT-533 @ offers and resolves an annotation only in the current text", []() {
        const std::string uri = "file:///test/an_overlay.mt";
        const auto broken = withCaret("annotation Fresh { }\n@Fre|\nclass A {}\nfunction broken( {\n");
        auto docMgr = makeDocManager(uri, "class A {}\n");
        require(docMgr->updateDocument(uri, broken.text, 2) == UpdateResult::Applied, "edit applies");
        CompletionHandler handler(docMgr.get());
        const auto items = handler.handleCompletion(uri, broken.caret);
        const auto* fresh = findItemWithLabel(items, "Fresh");
        require(fresh != nullptr, "Fresh is declared in the current text");
        require(countLabel(items, "Fresh") == 1 && countLabel(items, "Override") <= 1,
            "no annotation is listed twice");
        const auto resolved = handler.resolveCompletion(*fresh);
        require(resolved.documentation && resolved.documentation->find("@Fresh") != std::string::npos,
            "resolve should document @Fresh from the current text");
    });

    harness.addTest("MYT-533 @ offers an annotation from an imported file", []() {
        TempDir dir;
        dir.createFile("Tags.mt", "annotation Tagged { }\n");
        const std::string src = "import * from \"./Tags.mt\";\n@Tagged\nclass A {}\n";
        dir.createFile("main.mt", src);
        const std::string uri = UriUtils::filePathToUri((fs::path(dir.path()) / "main.mt").string());
        DocumentManager docMgr;
        docMgr.openDocument(uri, src, 1);
        docMgr.parseDocument(uri);
        CompletionHandler handler(&docMgr);
        auto items = handler.handleCompletion(uri, {1, 4});
        require(hasItemWithLabel(items, "Tagged"), "the imported annotation Tagged is offered");
    });
}

} // namespace

void registerMyt533CompletionTests(LspTestHarness& harness) {
    registerTypeParameterTests(harness);
    registerStringAndCommentTests(harness);
    registerResolveTests(harness);
    registerCurrentTextTests(harness);
}

} // namespace mtype::lsp::test
