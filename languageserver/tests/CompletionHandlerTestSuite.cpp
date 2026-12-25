#include "CompletionHandlerTestSuite.hpp"

#include "../src/handlers/CompletionHandler.hpp"
#include "../src/handlers/MemberCompletionProvider.hpp"
#include "../src/DocumentManager.hpp"
#include "../src/analysis/CompletionParse.hpp"
#include "../src/analysis/WorkspaceSymbolIndex.hpp"
#include "../../mType/environment/Environment.hpp"
#include "../../mType/environment/registry/ClassDefinition.hpp"
#include "../../mType/environment/registry/ClassRegistry.hpp"
#include "../src/utils/LSPTypes.hpp"
#include "../src/utils/UriUtils.hpp"
#include "CompletionTestHelpers.hpp"
#include "TempDir.hpp"
#include "TestFixtures.hpp"
#include "RepoRoot.hpp"

#include <algorithm>
#include <string>

namespace mtype::lsp::test {

namespace {

// hasItemWithLabel, findItemWithLabel, findAutoImportItem, detailContains,
// countLabel and completeAt live in CompletionTestHelpers.hpp (MYT-427).

// MYT-425 — declaring class/interface stamped into the resolve data.
std::string ownerOf(const CompletionItem* item) {
    if (!item || !item->data || !item->data->is_object()) return {};
    return item->data->value("owner", std::string{});
}

// =====================================================================
// MYT-425 — own, inherited, interface and Object members on `obj.`,
// filtered by private/protected visibility. Members are declared
// `public` unless the test is about access (the parser default is
// PRIVATE). The cursor sits right after the `.` of an existing call so
// the document stays parseable.
// =====================================================================

void registerInheritedMemberTests(LspTestHarness& harness) {

    harness.addTest("MYT-425 member completion lists inherited methods and fields", []() {
        auto items = completeAt("file:///test/inherited.mt",
            "class Animal {\n"                                  // 0
            "    public string name;\n"                         // 1
            "    public function speak(): void {}\n"            // 2
            "}\n"                                               // 3
            "class Dog extends Animal {\n"                      // 4
            "    public function bark(): void {}\n"             // 5
            "}\n"                                               // 6
            "Dog d = new Dog();\n"                              // 7
            "d.bark();\n",                                      // 8
            {8, 2});

        require(ownerOf(findItemWithLabel(items, "bark")) == "Dog", "own method bark() owned by Dog");
        require(ownerOf(findItemWithLabel(items, "speak")) == "Animal", "inherited speak() owned by Animal");
        require(hasItemWithKind(items, "name", static_cast<int>(CompletionItemKind::Field)),
            "inherited field name should be listed as a Field");
        require(detailContains(findItemWithLabel(items, "name"), "Animal field: string"),
            "inherited field detail should name its declaring class");
    });

    harness.addTest("MYT-425 member completion lists grandparent members", []() {
        auto items = completeAt("file:///test/grandparent.mt",
            "class Base {\n"                                    // 0
            "    public function fromBase(): void {}\n"         // 1
            "}\n"                                               // 2
            "class Middle extends Base {\n"                     // 3
            "    public function fromMiddle(): void {}\n"       // 4
            "}\n"                                               // 5
            "class Leaf extends Middle {\n"                     // 6
            "    public function fromLeaf(): void {}\n"         // 7
            "}\n"                                               // 8
            "Leaf leaf = new Leaf();\n"                         // 9
            "leaf.fromLeaf();\n",                               // 10
            {10, 5});

        require(ownerOf(findItemWithLabel(items, "fromLeaf")) == "Leaf", "own member");
        require(ownerOf(findItemWithLabel(items, "fromMiddle")) == "Middle", "parent member");
        require(ownerOf(findItemWithLabel(items, "fromBase")) == "Base", "grandparent member");
    });

    harness.addTest("MYT-425 an override is listed once, owned by the subclass", []() {
        auto items = completeAt("file:///test/override.mt",
            "class Animal {\n"                                          // 0
            "    public function speak(): string { return \"...\"; }\n" // 1
            "}\n"                                                       // 2
            "class Dog extends Animal {\n"                              // 3
            "    @Override\n"                                           // 4
            "    public function speak(): string { return \"woof\"; }\n" // 5
            "}\n"                                                       // 6
            "Dog d = new Dog();\n"                                      // 7
            "d.speak();\n",                                             // 8
            {8, 2});

        require(countLabel(items, "speak") == 1, "speak() should be listed exactly once");
        const auto* speak = findItemWithLabel(items, "speak");
        require(ownerOf(speak) == "Dog", "the override should own the item");
        require(!detailContains(speak, "overloads"), "an override is not a second overload");
    });

    harness.addTest("MYT-425 generic parent members show substituted types", []() {
        auto items = completeAt("file:///test/generic_parent.mt",
            "class Box<T> {\n"                                          // 0
            "    public T value;\n"                                     // 1
            "    public function get(): T { return this.value; }\n"     // 2
            "    public function put(T v): void { this.value = v; }\n"  // 3
            "}\n"                                                       // 4
            "class IntBox extends Box<Int> {\n"                         // 5
            "}\n"                                                       // 6
            "IntBox ib = new IntBox();\n"                               // 7
            "ib.get();\n",                                              // 8
            {8, 3});

        const auto* get = findItemWithLabel(items, "get");
        require(ownerOf(get) == "Box", "get() is inherited from Box");
        require(detailContains(get, "Box.get(): Int"), "get() should return Int through extends Box<Int>");
        require(detailContains(findItemWithLabel(items, "put"), "Box.put(Int v)"),
            "put(T v) should take Int through extends Box<Int>");
        require(detailContains(findItemWithLabel(items, "value"), "Box field: Int"),
            "inherited field T value should be typed Int");
    });

    harness.addTest("MYT-425 Object members are listed without a this parameter", []() {
        auto items = completeAt("file:///test/object_members.mt",
            "class Plain {\n"                                   // 0
            "    public function own(): void {}\n"              // 1
            "}\n"                                               // 2
            "Plain p = new Plain();\n"                          // 3
            "p.own();\n",                                       // 4
            {4, 2});

        require(hasItemWithLabel(items, "own"), "own members still listed");
        for (const char* name : {"toString", "equals", "hashCode", "getClass"}) {
            require(ownerOf(findItemWithLabel(items, name)) == "Object",
                std::string(name) + "() should be listed, owned by Object");
        }
        const auto* equals = findItemWithLabel(items, "equals");
        require(equals->insertText && *equals->insertText == "equals(${1:other})$0",
            "equals snippet must have one placeholder (no this)");
        const auto* toString = findItemWithLabel(items, "toString");
        require(toString->insertText && *toString->insertText == "toString()$0",
            "toString snippet must be empty-params (no this)");
        require(detailContains(equals, "Object.equals(Object other): bool"), "equals detail");
        require(detailContains(findItemWithLabel(items, "getClass"), "Object.getClass(): Class"),
            "getClass returns the reflection Class");
    });

    harness.addTest("MYT-425 static access lists the class's own statics only", []() {
        auto items = completeAt("file:///test/static_inherited.mt",
            "class Parent {\n"                                  // 0
            "    public static function ps(): void {}\n"        // 1
            "}\n"                                               // 2
            "class Child extends Parent {\n"                    // 3
            "    public static function cs(): void {}\n"        // 4
            "}\n"                                               // 5
            "Child::cs();\n",                                   // 6
            {6, 7});

        require(hasItemWithLabel(items, "cs"), "Child:: lists Child's statics");
        require(!hasItemWithLabel(items, "ps"),
            "Child:: must not list Parent's statics (the runtime resolves Child::m in Child only)");
        require(!hasItemWithLabel(items, "toString"), "Object has no statics");
    });

    harness.addTest("MYT-425 super. on a generic parent substitutes its type args", []() {
        auto items = completeAt("file:///test/super_generic.mt",
            "class Box<T> {\n"                                          // 0
            "    public function get(): T { return null; }\n"           // 1
            "}\n"                                                       // 2
            "class IntBox extends Box<Int> {\n"                         // 3
            "    public function probe(): void {\n"                     // 4
            "        super.get();\n"                                    // 5
            "    }\n"                                                   // 6
            "}\n",                                                      // 7
            {5, 14});

        const auto* get = findItemWithLabel(items, "get");
        require(ownerOf(get) == "Box", "super. should resolve Box<Int> to Box");
        require(detailContains(get, "): Int"), "super.get() should return Int");
    });

    harness.addTest("MYT-425 member completion follows an imported parent", []() {
        TempDir dir;
        dir.createFile("Base.mt",
            "class Base {\n"
            "    public function inherited(): void {}\n"
            "}\n");
        const std::string src =
            "import { Base } from \"./Base.mt\";\n"             // 0
            "class Kid extends Base {\n"                        // 1
            "}\n"                                               // 2
            "Kid k = new Kid();\n"                              // 3
            "k.inherited();\n";                                 // 4
        dir.createFile("main.mt", src);
        const std::string uri = UriUtils::filePathToUri((fs::path(dir.path()) / "main.mt").string());

        DocumentManager docMgr;
        docMgr.openDocument(uri, src, 1);
        docMgr.parseDocument(uri);
        CompletionHandler handler(&docMgr);
        auto items = handler.handleCompletion(uri, {4, 2});

        require(ownerOf(findItemWithLabel(items, "inherited")) == "Base",
            "a parent from another file should contribute its members");
    });
}

void registerInterfaceMemberTests(LspTestHarness& harness) {

    harness.addTest("MYT-425 interface receiver lists the full extends graph", []() {
        auto items = completeAt("file:///test/iface_receiver.mt",
            "interface Named {\n"                                       // 0
            "    function name(): string;\n"                            // 1
            "}\n"                                                       // 2
            "interface Shape extends Named {\n"                         // 3
            "    function area(): int;\n"                               // 4
            "}\n"                                                       // 5
            "class Square implements Shape {\n"                         // 6
            "    public function name(): string { return \"sq\"; }\n"   // 7
            "    public function area(): int { return 4; }\n"           // 8
            "}\n"                                                       // 9
            "Shape s = new Square();\n"                                 // 10
            "s.area();\n",                                              // 11
            {11, 2});

        require(ownerOf(findItemWithLabel(items, "area")) == "Shape", "area() from Shape");
        require(ownerOf(findItemWithLabel(items, "name")) == "Named", "name() from the extended Named");
        require(ownerOf(findItemWithLabel(items, "toString")) == "Object",
            "MYT-723: interface receivers list Object's methods too");
    });

    harness.addTest("MYT-425 interface member detail substitutes extends generic args", []() {
        auto items = completeAt("file:///test/iface_generic.mt",
            "class Apple {\n"                                           // 0
            "}\n"                                                       // 1
            "interface Supplier<T> {\n"                                 // 2
            "    function get(): T;\n"                                  // 3
            "}\n"                                                       // 4
            "interface AppleSupplier extends Supplier<Apple> {\n"       // 5
            "    function extra(): void;\n"                             // 6
            "}\n"                                                       // 7
            "class Orchard implements AppleSupplier {\n"                // 8
            "    public function get(): Apple { return new Apple(); }\n" // 9
            "    public function extra(): void {}\n"                    // 10
            "}\n"                                                       // 11
            "AppleSupplier s = new Orchard();\n"                        // 12
            "s.extra();\n",                                             // 13
            {13, 2});

        const auto* get = findItemWithLabel(items, "get");
        require(ownerOf(get) == "Supplier", "get() is declared on Supplier");
        require(detailContains(get, "Supplier.get(): Apple"), "T should be substituted with Apple");
        require(!detailContains(get, "): T"), "the raw type parameter must not leak into the detail");
    });

    harness.addTest("MYT-425 abstract class also lists unimplemented interface methods", []() {
        auto items = completeAt("file:///test/abstract_iface.mt",
            "interface Named {\n"                                       // 0
            "    function name(): string;\n"                            // 1
            "}\n"                                                       // 2
            "interface Shape extends Named {\n"                         // 3
            "    function area(): int;\n"                               // 4
            "}\n"                                                       // 5
            "abstract class Base implements Shape {\n"                  // 6
            "    public abstract function area(): int;\n"               // 7
            "}\n"                                                       // 8
            "class Square extends Base {\n"                             // 9
            "    public function area(): int { return 4; }\n"           // 10
            "    public function name(): string { return \"sq\"; }\n"   // 11
            "}\n"                                                       // 12
            "Base b = new Square();\n"                                  // 13
            "b.area();\n",                                              // 14
            {14, 2});

        require(ownerOf(findItemWithLabel(items, "name")) == "Named",
            "Named.name() is reachable through Base's interfaces");
        require(ownerOf(findItemWithLabel(items, "area")) == "Base",
            "Base's own abstract area() wins over Shape.area()");
        require(countLabel(items, "area") == 1, "area() listed once");
    });
}

void registerVisibilityTests(LspTestHarness& harness) {

    harness.addTest("MYT-425 protected members are visible from subclasses only", []() {
        const std::string uri = "file:///test/protected.mt";
        auto docMgr = makeDocManager(uri,
            "class Base {\n"                                    // 0
            "    protected function guarded(): void {}\n"       // 1
            "    public function open(): void {}\n"             // 2
            "}\n"                                               // 3
            "class Kid extends Base {\n"                        // 4
            "    public function probe(): void {\n"             // 5
            "        this.open();\n"                            // 6
            "    }\n"                                           // 7
            "}\n"                                               // 8
            "Kid k = new Kid();\n"                              // 9
            "k.open();\n");                                     // 10
        CompletionHandler handler(docMgr.get());

        auto inside = handler.handleCompletion(uri, {6, 13});
        require(hasItemWithLabel(inside, "guarded"), "protected member visible inside a subclass");
        auto outside = handler.handleCompletion(uri, {10, 2});
        require(!hasItemWithLabel(outside, "guarded"), "protected member hidden at top level");
        require(hasItemWithLabel(outside, "open"), "public member visible at top level");
    });

    harness.addTest("MYT-425 private members stay within the declaring class", []() {
        const std::string uri = "file:///test/private.mt";
        auto docMgr = makeDocManager(uri,
            "class Base {\n"                                    // 0
            "    private function secret(): void {}\n"          // 1
            "    public function open(): void {}\n"             // 2
            "    public function inside(): void {\n"            // 3
            "        this.open();\n"                            // 4
            "    }\n"                                           // 5
            "}\n"                                               // 6
            "class Kid extends Base {\n"                        // 7
            "    public function probe(): void {\n"             // 8
            "        this.open();\n"                            // 9
            "    }\n"                                           // 10
            "}\n");                                             // 11
        CompletionHandler handler(docMgr.get());

        auto inBase = handler.handleCompletion(uri, {4, 13});
        require(hasItemWithLabel(inBase, "secret"), "private member visible in its declaring class");
        auto inKid = handler.handleCompletion(uri, {9, 13});
        require(!hasItemWithLabel(inKid, "secret"), "private member hidden from a subclass");
        require(hasItemWithLabel(inKid, "open"), "public inherited member visible from a subclass");
    });

    harness.addTest("MYT-425 member cache is keyed by the enclosing class", []() {
        // Same receiver type, same document version, two enclosing classes:
        // a cache keyed only by (uri, version, type) would leak `secret`.
        const std::string uri = "file:///test/cache_scope.mt";
        auto docMgr = makeDocManager(uri,
            "class Base {\n"                                    // 0
            "    private function secret(): void {}\n"          // 1
            "    public function open(): void {}\n"             // 2
            "    public function inside(): void {\n"            // 3
            "        Base other = new Base();\n"                // 4
            "        other.open();\n"                           // 5
            "    }\n"                                           // 6
            "}\n"                                               // 7
            "Base b = new Base();\n"                            // 8
            "b.open();\n");                                     // 9
        CompletionHandler handler(docMgr.get());

        auto inside = handler.handleCompletion(uri, {5, 14});
        require(hasItemWithLabel(inside, "secret"), "inside Base, another Base's private member is visible");
        auto outside = handler.handleCompletion(uri, {9, 2});
        require(!hasItemWithLabel(outside, "secret"), "the cached in-class result must not leak to top level");
    });
}

void registerResolveTests(LspTestHarness& harness) {

    harness.addTest("MYT-425 resolve documents Object and interface members", []() {
        const std::string uri = "file:///test/resolve_hierarchy.mt";
        auto docMgr = makeDocManager(uri,
            "interface Named {\n"                                       // 0
            "    function name(): string;\n"                            // 1
            "}\n"                                                       // 2
            "class Tag implements Named {\n"                            // 3
            "    public function name(): string { return \"t\"; }\n"    // 4
            "}\n"                                                       // 5
            "Named n = new Tag();\n"                                    // 6
            "Tag t = new Tag();\n"                                      // 7
            "n.name();\n"                                               // 8
            "t.name();\n");                                             // 9
        CompletionHandler handler(docMgr.get());

        auto ifaceItems = handler.handleCompletion(uri, {8, 2});
        const auto* name = findItemWithLabel(ifaceItems, "name");
        require(name != nullptr, "interface receiver lists name()");
        auto resolvedName = handler.resolveCompletion(*name);
        require(resolvedName.documentation
                && resolvedName.documentation->find("Named.name(") != std::string::npos,
            "resolve should document the interface method");

        auto classItems = handler.handleCompletion(uri, {9, 2});
        const auto* toString = findItemWithLabel(classItems, "toString");
        require(toString != nullptr, "class receiver lists Object.toString()");
        auto resolvedToString = handler.resolveCompletion(*toString);
        require(resolvedToString.documentation
                && resolvedToString.documentation->find("Object.toString(") != std::string::npos,
            "resolve should document the implicit Object method");
    });
}


// =====================================================================
// MYT-496 — receivers keep their generic arguments and array shape, and
// chained receivers (`b.get().`, `a[0].`, `h.apple.`) complete.
// =====================================================================

const char* kBoxClass =
    "class Box<T> {\n"                                          // 0
    "    public T value;\n"                                     // 1
    "    public function get(): T { return this.value; }\n"     // 2
    "    public function put(T v): void { this.value = v; }\n"  // 3
    "}\n";                                                      // 4

const char* kAppleClass =
    "class Apple {\n"                                           // 0
    "    public function crunch(): void {}\n"                   // 1
    "}\n";                                                      // 2

void registerReceiverGenericTests(LspTestHarness& harness) {

    harness.addTest("MYT-496 local Box<Int> receiver substitutes T", []() {
        auto items = completeAt("file:///test/local_generic.mt",
            std::string(kBoxClass) +
            "Box<Int> b = new Box<Int>();\n"                            // 5
            "b.get();\n",                                               // 6
            {6, 2});
        require(detailContains(findItemWithLabel(items, "get"), "Box.get(): Int"),
            "get() on a Box<Int> local should return Int");
        require(detailContains(findItemWithLabel(items, "put"), "Box.put(Int v)"),
            "put(T v) on a Box<Int> local should take Int");
        require(detailContains(findItemWithLabel(items, "value"), "Box field: Int"),
            "field T value on a Box<Int> local should be Int");
    });

    harness.addTest("MYT-496 parameter Box<Int> receiver substitutes T", []() {
        auto items = completeAt("file:///test/param_generic.mt",
            std::string(kBoxClass) +
            "function use(Box<Int> b): void {\n"                        // 5
            "    b.get();\n"                                            // 6
            "}\n",                                                      // 7
            {6, 6});
        require(detailContains(findItemWithLabel(items, "get"), "Box.get(): Int"),
            "get() on a Box<Int> parameter should return Int");
    });

    harness.addTest("MYT-496 member typed List<T> renders as List<Int>", []() {
        auto items = completeAt("file:///test/nested_generic.mt",
            "class Crate<T> {\n"                                        // 0
            "    public List<T> items;\n"                               // 1
            "    public function all(): List<T> { return null; }\n"     // 2
            "}\n"                                                       // 3
            "Crate<Int> c = new Crate<Int>();\n"                        // 4
            "c.all();\n",                                               // 5
            {5, 2});
        require(detailContains(findItemWithLabel(items, "all"), "Crate.all(): List<Int>"),
            "all(): List<T> should render List<Int>");
        require(detailContains(findItemWithLabel(items, "items"), "Crate field: List<Int>"),
            "field List<T> items should render List<Int>");
    });

    harness.addTest("MYT-496 different instantiations do not share the member cache", []() {
        const std::string uri = "file:///test/instantiations.mt";
        auto docMgr = makeDocManager(uri,
            std::string(kBoxClass) +
            "Box<Int> a = new Box<Int>();\n"                            // 5
            "Box<String> s = new Box<String>();\n"                      // 6
            "a.get();\n"                                                // 7
            "s.get();\n");                                              // 8
        CompletionHandler handler(docMgr.get());
        auto ints = handler.handleCompletion(uri, {7, 2});
        auto strings = handler.handleCompletion(uri, {8, 2});
        require(detailContains(findItemWithLabel(ints, "get"), "Box.get(): Int"), "a.get() returns Int");
        require(detailContains(findItemWithLabel(strings, "get"), "Box.get(): String"),
            "s.get() returns String, not the cached Box<Int> answer");
    });

    harness.addTest("MYT-496 array receiver lists length and Object's methods", []() {
        const std::string uri = "file:///test/array_receiver.mt";
        auto docMgr = makeDocManager(uri,
            "class Foo {\n"                                             // 0
            "    public function bar(): void {}\n"                      // 1
            "}\n"                                                       // 2
            "Foo[] fs = new Foo[2];\n"                                  // 3
            "int n = fs.length;\n");                                    // 4
        CompletionHandler handler(docMgr.get());
        auto items = handler.handleCompletion(uri, {4, 11});
        const auto* length = findItemWithLabel(items, "length");
        require(length != nullptr && length->kind == static_cast<int>(CompletionItemKind::Field),
            "Foo[] should list the length field");
        require(detailContains(length, "Array field: int"), "length is an int owned by the implicit Array");
        require(!hasItemWithLabel(items, "bar"), "an array must not list its element's members");
        require(ownerOf(findItemWithLabel(items, "toString")) == "Object",
            "MYT-723: Object's methods are callable on an array receiver");

        auto resolved = handler.resolveCompletion(*length);
        require(resolved.documentation && resolved.documentation->find("Array field: int") != std::string::npos,
            "resolve should document the array's length");
    });
}

void registerChainedReceiverTests(LspTestHarness& harness) {

    harness.addTest("MYT-496 chained call receiver lists the return type's members", []() {
        auto items = completeAt("file:///test/chain_call.mt",
            std::string(kAppleClass) +
            "class Box<T> {\n"                                          // 3
            "    public function get(): T { return null; }\n"           // 4
            "}\n"                                                       // 5
            "Box<Apple> b = new Box<Apple>();\n"                        // 6
            "b.get().crunch();\n",                                      // 7
            {7, 8});
        require(hasItemWithLabel(items, "crunch"), "b.get() is an Apple: crunch() expected");
        require(!hasItemWithLabel(items, "get"), "Box's own members must not be listed for b.get().");
        require(!hasItemWithLabel(items, "class"), "a member list, not the general list");
    });

    harness.addTest("MYT-496 chained index receiver lists the element's members", []() {
        auto items = completeAt("file:///test/chain_index.mt",
            std::string(kAppleClass) +
            "Apple[] apples = new Apple[2];\n"                          // 3
            "apples[0].crunch();\n",                                    // 4
            {4, 10});
        require(hasItemWithLabel(items, "crunch"), "apples[0] is an Apple: crunch() expected");
        require(!hasItemWithLabel(items, "length"), "an element is not an array");
    });

    harness.addTest("MYT-496 chained field receiver lists the field type's members", []() {
        auto items = completeAt("file:///test/chain_field.mt",
            std::string(kAppleClass) +
            "class Holder {\n"                                          // 3
            "    public Apple apple;\n"                                 // 4
            "}\n"                                                       // 5
            "Holder h = new Holder();\n"                                // 6
            "h.apple.crunch();\n",                                      // 7
            {7, 8});
        require(hasItemWithLabel(items, "crunch"), "h.apple is an Apple: crunch() expected");
    });

    harness.addTest("MYT-496 chained Class::field receiver lists the field type's members", []() {
        auto items = completeAt("file:///test/chain_static_field.mt",
            std::string(kAppleClass) +
            "class App {\n"                                             // 3
            "    public static Apple a;\n"                              // 4
            "}\n"                                                       // 5
            "App::a.crunch();\n",                                       // 6
            {6, 7});
        require(hasItemWithLabel(items, "crunch"), "App::a is an Apple: crunch() expected");
    });

    harness.addTest("MYT-496 chained new-expression receiver lists the class's members", []() {
        auto items = completeAt("file:///test/chain_new.mt",
            std::string(kAppleClass) +
            "new Apple().crunch();\n",                                  // 3
            {3, 12});
        require(hasItemWithLabel(items, "crunch"), "new Apple() is an Apple: crunch() expected");
    });

    harness.addTest("MYT-496 unresolvable chained receiver falls back to the general list", []() {
        auto items = completeAt("file:///test/chain_unknown.mt",
            "function main(): void {\n"                                 // 0
            "    unknownFn().foo();\n"                                  // 1
            "}\n",                                                      // 2
            {1, 16});
        require(hasItemWithLabel(items, "class"),
            "an untypable receiver keeps the pre-MYT-496 general list");
    });
}

void registerResolveVisibilityTests(LspTestHarness& harness) {

    harness.addTest("MYT-496 resolve overload count ignores invisible overloads", []() {
        const std::string uri = "file:///test/resolve_visibility.mt";
        auto docMgr = makeDocManager(uri,
            "class Box {\n"                                             // 0
            "    private function put(int v): void {}\n"                // 1
            "    public function put(string s): void {}\n"              // 2
            "}\n"                                                       // 3
            "Box b = new Box();\n"                                      // 4
            "b.put(\"x\");\n");                                         // 5
        CompletionHandler handler(docMgr.get());
        auto items = handler.handleCompletion(uri, {5, 2});
        const auto* put = findItemWithLabel(items, "put");
        require(put != nullptr, "the public put(string) is visible from top-level code");
        require(detailContains(put, "Box.put(string s)") && !detailContains(put, "overloads"),
            "the item shows the one visible overload");

        auto resolved = handler.resolveCompletion(*put);
        require(resolved.documentation.has_value(), "resolve should document put");
        const std::string& md = *resolved.documentation;
        require(md.find("Box.put(string s)") != std::string::npos,
            "resolve should show the visible overload, not the private put(int), got: " + md);
        require(md.find("overloads") == std::string::npos,
            "resolve must not count the private overload, got: " + md);
    });
}

// =====================================================================
// MYT-497 — bare field receivers inside methods.
// =====================================================================

const char* kBareFieldCar =
    "class Engine {\n"                                          // 0
    "    public function start(int power): void {}\n"           // 1
    "    public function stop(): void {}\n"                     // 2
    "}\n"                                                       // 3
    "class Holder<T> {\n"                                       // 4
    "    protected T engine;\n"                                 // 5
    "}\n"                                                       // 6
    "class Car extends Holder<Engine> {\n"                      // 7
    "    public function go(): void {\n"                        // 8
    "        engine.start(1);\n"                                // 9
    "    }\n"                                                   // 10
    "}\n";                                                      // 11

void registerMyt497Tests(LspTestHarness& harness) {

    harness.addTest("MYT-497 bare inherited field receiver lists the field type's members", []() {
        auto items = completeAt("file:///test/bare_field.mt", kBareFieldCar, {9, 15});
        require(hasItemWithLabel(items, "start") && hasItemWithLabel(items, "stop"),
            "engine is Holder<Engine>'s T engine: Engine's start()/stop() expected");
        require(!hasItemWithLabel(items, "go"), "Car's own members must not be listed for engine.");
        require(!hasItemWithLabel(items, "class"), "a member list, not the general list");
    });

    // Own members first, then each `extends` hop, Object last — within a
    // kind. `alpha` / `axles` sort first alphabetically, so a label-first
    // order would put the inherited ones on top.
    harness.addTest("MYT-497 own members rank above inherited and Object members", []() {
        auto items = completeAt("file:///test/ranking.mt",
            "class Vehicle {\n"                                         // 0
            "    public int axles;\n"                                   // 1
            "    public function alpha(): void {}\n"                    // 2
            "}\n"                                                       // 3
            "class Car extends Vehicle {\n"                             // 4
            "    public int zoom;\n"                                    // 5
            "    public function drive(): void {}\n"                    // 6
            "}\n"                                                       // 7
            "Car c = new Car();\n"                                      // 8
            "c.drive();\n",                                             // 9
            {9, 2});
        auto sortOf = [&](const std::string& label) {
            const auto* item = findItemWithLabel(items, label);
            require(item != nullptr && item->sortText.has_value(), "expected a sorted item for " + label);
            return *item->sortText;
        };
        require(sortOf("drive") < sortOf("alpha"), "own drive() before inherited alpha()");
        require(sortOf("alpha") < sortOf("toString"), "inherited alpha() before Object's toString()");
        require(sortOf("zoom") < sortOf("axles"), "own zoom before inherited axles");

        const auto drive = std::find_if(items.begin(), items.end(),
            [](const CompletionItem& item) { return item.label == "drive"; });
        const auto alpha = std::find_if(items.begin(), items.end(),
            [](const CompletionItem& item) { return item.label == "alpha"; });
        require(drive < alpha, "the returned list is sorted by sortText too");
    });
}

// MYT-426 — member completion is cached per parse, not per version: a
// re-parse after an imported file changed keeps the document's version.
const std::string kDogBark =
    "class Dog {\n"
    "    public function bark(): void {}\n"
    "}\n";
const std::string kDogBarkFetch =
    "class Dog {\n"
    "    public function bark(): void {}\n"
    "    public function fetch(): void {}\n"
    "}\n";
const std::string kDogUser =
    "import { Dog } from \"./Dog.mt\";\n"                   // 0
    "Dog d = new Dog();\n"                                  // 1
    "d.bark();\n";                                          // 2

void registerImportFreshnessTests(LspTestHarness& harness) {

    harness.addTest("MYT-426 member completion refreshes when an import changes at the same version", []() {
        TempDir dir;
        dir.createFile("Dog.mt", kDogBark);
        dir.createFile("main.mt", kDogUser);
        const std::string uri = UriUtils::filePathToUri((fs::path(dir.path()) / "main.mt").string());
        DocumentManager docMgr;
        docMgr.openDocument(uri, kDogUser, 1);
        CompletionHandler handler(&docMgr);
        auto before = handler.handleCompletion(uri, {2, 2});
        require(hasItemWithLabel(before, "bark") && !hasItemWithLabel(before, "fetch"),
            "precondition: only bark()");

        dir.createFile("Dog.mt", kDogBarkFetch);
        docMgr.clearImportCache();
        docMgr.parseDocument(uri); // what a watched-file refresh does: same version
        auto after = handler.handleCompletion(uri, {2, 2});
        require(hasItemWithLabel(after, "fetch"), "the re-parse's fetch() must be listed");
    });

    harness.addTest("MYT-426 a reopened document doesn't reuse the old member cache", []() {
        TempDir dir;
        dir.createFile("Dog.mt", kDogBark);
        dir.createFile("main.mt", kDogUser);
        const std::string uri = UriUtils::filePathToUri((fs::path(dir.path()) / "main.mt").string());
        DocumentManager docMgr;
        docMgr.openDocument(uri, kDogUser, 1);
        CompletionHandler handler(&docMgr);
        require(!hasItemWithLabel(handler.handleCompletion(uri, {2, 2}), "fetch"),
            "precondition: no fetch() yet");

        docMgr.closeDocument(uri);
        dir.createFile("Dog.mt", kDogBarkFetch);
        docMgr.clearImportCache();
        docMgr.openDocument(uri, kDogUser, 1); // reopened at the same version
        require(hasItemWithLabel(handler.handleCompletion(uri, {2, 2}), "fetch"),
            "the reopened document's fetch() must be listed");
    });
}

// =====================================================================
// MYT-428 — the member receiver is the node the caret's CompletionParse
// puts before the placeholder, typed with ReceiverTypeResolver: any
// expression, across lines. The editor flow throughout: the document
// parsed, then the user typed the half-finished line (completeAfterEdit).
// =====================================================================

const char* kReceiverClasses =
    "class Apple {\n"                                                        // 0
    "    public function crunch(): void {}\n"                                // 1
    "}\n"                                                                    // 2
    "class Holder {\n"                                                       // 3
    "    public Apple apple;\n"                                              // 4
    "    public static Apple spare;\n"                                       // 5
    "    public function make(): Apple { return new Apple(); }\n"           // 6
    "    public static function create(): Apple { return new Apple(); }\n"  // 7
    "    public function all(): Apple[] { Apple[] xs = new Apple[2]; return xs; }\n"  // 8
    "}\n"                                                                    // 9
    "class Base {\n"                                                         // 10
    "    public Apple seed;\n"                                               // 11
    "    protected function guarded(): void {}\n"                            // 12
    "    public function make(): Apple { return new Apple(); }\n"           // 13
    "}\n";                                                                   // 14

// kReceiverClasses + `goodTail` parsed, then edited to kReceiverClasses +
// `brokenTail` (one `|` caret), which doesn't parse.
std::vector<CompletionItem> completeReceiverMidEdit(const std::string& uri,
                                                    const std::string& goodTail,
                                                    const std::string& brokenTail) {
    return completeAfterEdit(uri, std::string(kReceiverClasses) + goodTail,
                             std::string(kReceiverClasses) + brokenTail);
}

// A Kid extends Base whose run() body is `body` (one statement line).
std::string kidRunning(const std::string& body) {
    return "class Kid extends Base {\n"
           "    public function run(): void {\n"
           "        " + body + "\n"
           "    }\n"
           "}\n";
}

bool isAppleList(const std::vector<CompletionItem>& items) {
    return hasItemWithLabel(items, "crunch") && !hasItemWithLabel(items, "class");
}

void registerMyt428ReceiverTests(LspTestHarness& harness) {

    harness.addTest("MYT-428 call receiver h.make(). lists the return type's members mid-edit", []() {
        auto items = completeReceiverMidEdit("file:///test/r_call.mt",
            "Holder h = new Holder();\nh.make().crunch();\n",
            "Holder h = new Holder();\nh.make().|\n");
        require(isAppleList(items), "h.make() is an Apple: crunch() expected, not the general list");
        require(!hasItemWithLabel(items, "make"), "Holder's own members must not be listed");
    });

    harness.addTest("MYT-428 this.f. lists the field type's members mid-edit", []() {
        const std::string user =
            "class User {\n"
            "    public Apple apple;\n"
            "    public function run(): void {\n"
            "        %BODY%\n"
            "    }\n"
            "}\n";
        auto with = [&](const std::string& body) {
            std::string s = user;
            s.replace(s.find("%BODY%"), 6, body);
            return s;
        };
        auto items = completeReceiverMidEdit("file:///test/r_this_field.mt",
            with("this.apple.crunch();"), with("this.apple.|"));
        require(isAppleList(items), "this.apple is an Apple: crunch() expected");
    });

    harness.addTest("MYT-428 xs[0]. lists the element's members mid-edit", []() {
        auto items = completeReceiverMidEdit("file:///test/r_index.mt",
            "Apple[] apples = new Apple[2];\napples[0].crunch();\n",
            "Apple[] apples = new Apple[2];\napples[0].|\n");
        require(isAppleList(items), "apples[0] is an Apple: crunch() expected");
        require(!hasItemWithLabel(items, "length"), "an element is not an array");
    });

    harness.addTest("MYT-428 new Foo(). lists the class's members mid-edit", []() {
        auto items = completeReceiverMidEdit("file:///test/r_new.mt",
            "new Apple().crunch();\n", "new Apple().|\n");
        require(isAppleList(items), "new Apple() is an Apple: crunch() expected");
    });

    harness.addTest("MYT-428 super. lists the parent's members mid-edit", []() {
        auto items = completeReceiverMidEdit("file:///test/r_super.mt",
            kidRunning("super.guarded();"), kidRunning("super.|"));
        require(hasItemWithLabel(items, "guarded"), "Base's protected guarded() is visible from Kid");
        require(hasItemWithLabel(items, "make") && hasItemWithLabel(items, "seed"), "Base's public members");
        require(!hasItemWithLabel(items, "run") && !hasItemWithLabel(items, "class"),
            "super. lists Base, not Kid's own run() or the general list");
    });

    harness.addTest("MYT-428 super.m(). lists the parent method's return type members", []() {
        auto items = completeReceiverMidEdit("file:///test/r_super_call.mt",
            kidRunning("super.make().crunch();"), kidRunning("super.make().|"));
        require(isAppleList(items), "super.make() is an Apple: crunch() expected");
    });

    harness.addTest("MYT-428 super.f. lists the parent field's type members", []() {
        auto items = completeReceiverMidEdit("file:///test/r_super_field.mt",
            kidRunning("super.seed.crunch();"), kidRunning("super.seed.|"));
        require(isAppleList(items), "super.seed is an Apple: crunch() expected");
    });

    harness.addTest("MYT-428 Cls::field. lists the static field type's members mid-edit", []() {
        auto items = completeReceiverMidEdit("file:///test/r_static_field.mt",
            "Holder::spare.crunch();\n", "Holder::spare.|\n");
        require(isAppleList(items), "Holder::spare is an Apple: crunch() expected");
    });

    harness.addTest("MYT-428 Cls:: lists the class's statics mid-edit", []() {
        auto items = completeReceiverMidEdit("file:///test/r_static.mt",
            "Holder::create();\n", "Holder::|\n");
        require(hasItemWithLabel(items, "create") && hasItemWithLabel(items, "spare"),
            "Holder:: lists the static create() and spare");
        require(!hasItemWithLabel(items, "make") && !hasItemWithLabel(items, "apple"),
            "instance members are not listed on Holder::");
    });

    harness.addTest("MYT-428 Cls::m(). lists the static method's return type members", []() {
        auto items = completeReceiverMidEdit("file:///test/r_static_call.mt",
            "Holder::create().crunch();\n", "Holder::create().|\n");
        require(isAppleList(items), "Holder::create() is an Apple: crunch() expected");
    });

    harness.addTest("MYT-428 a cast receiver ((Foo) x). lists the cast type's members", []() {
        auto items = completeReceiverMidEdit("file:///test/r_cast.mt",
            "function peel(Object o): void {\n    ((Apple) o).crunch();\n}\n",
            "function peel(Object o): void {\n    ((Apple) o).|\n}\n");
        require(isAppleList(items), "((Apple) o) is an Apple: crunch() expected");
    });

    harness.addTest("MYT-428 a multi-line chain whose . starts the line completes", []() {
        auto items = completeReceiverMidEdit("file:///test/r_multiline.mt",
            "Holder h = new Holder();\nh\n    .make()\n    .crunch();\n",
            "Holder h = new Holder();\nh\n    .make()\n    .|\n");
        require(isAppleList(items), "h.make() across lines is an Apple: crunch() expected");
    });

    harness.addTest("MYT-428 a multi-line chain completes in a document that parses", []() {
        // No overlay here: the whole text parses, so only the AST receiver
        // (not the caret's line, `    .`) can find `h.make()`.
        auto items = completeMarked("file:///test/r_multiline_parsed.mt",
            std::string(kReceiverClasses) +
            "Holder h = new Holder();\nh\n    .make()\n    .|crunch();\n");
        require(isAppleList(items), "h.make() across lines is an Apple: crunch() expected");
    });

    harness.addTest("MYT-428 a caret on the line after `h.` lists h's members", []() {
        auto items = completeReceiverMidEdit("file:///test/r_next_line.mt",
            "Holder h = new Holder();\nh.make();\n",
            "Holder h = new Holder();\nh.\n    |\n");
        require(hasItemWithLabel(items, "make") && hasItemWithLabel(items, "apple"),
            "h. on the previous line: Holder's members expected");
        require(!hasItemWithLabel(items, "class"), "a member list, not the general list");
    });

    harness.addTest("MYT-428 a typed prefix after a chain filters and replaces it", []() {
        auto items = completeReceiverMidEdit("file:///test/r_prefix.mt",
            "Holder h = new Holder();\nh.make().crunch();\n",
            "Holder h = new Holder();\nh.make().cr|\n");
        const auto* crunch = findItemWithLabel(items, "crunch");
        require(crunch != nullptr, "crunch() matches the typed `cr`");
        require(crunch->textEdit.has_value(), "the item replaces the typed prefix");
        require(crunch->textEdit->range.start.character == 9 && crunch->textEdit->range.end.character == 11,
            "the edit covers exactly `cr` (columns 9-11)");
    });
}

// MYT-428 AC — generic T resolves for method return types and for-each
// loops (TypeNames spellings + substituteTypeArgs; mid-edit).
const char* kListInterface =
    "interface List<T> {\n"
    "    function get(int index): T;\n"
    "}\n";

void registerMyt428GenericTests(LspTestHarness& harness) {

    harness.addTest("MYT-428 Box<Apple> b; b.get(). resolves T to Apple mid-edit", []() {
        auto items = completeReceiverMidEdit("file:///test/g_box_get.mt",
            std::string(kBoxClass) + "Box<Apple> b = new Box<Apple>();\nb.get().crunch();\n",
            std::string(kBoxClass) + "Box<Apple> b = new Box<Apple>();\nb.get().|\n");
        require(isAppleList(items), "b.get() is an Apple: crunch() expected");
    });

    harness.addTest("MYT-428 Box<Apple> b. shows get(): Apple mid-edit", []() {
        auto items = completeReceiverMidEdit("file:///test/g_box_detail.mt",
            std::string(kBoxClass) + "Box<Apple> b = new Box<Apple>();\nb.get();\n",
            std::string(kBoxClass) + "Box<Apple> b = new Box<Apple>();\nb.|\n");
        require(detailContains(findItemWithLabel(items, "get"), "Box.get(): Apple"),
            "get(): T on a Box<Apple> renders Apple");
    });

    harness.addTest("MYT-428 a for-each variable over List<Apple> lists Apple's members", []() {
        const std::string head = std::string(kListInterface) +
            "function eat(List<Apple> xs): void {\n"
            "    for (Apple a : xs) {\n";
        const std::string tail = "    }\n}\n";
        auto items = completeReceiverMidEdit("file:///test/g_foreach.mt",
            head + "        a.crunch();\n" + tail, head + "        a.|\n" + tail);
        require(isAppleList(items), "a is an Apple: crunch() expected");
    });

    harness.addTest("MYT-428 xs.get(0). on a List<Apple> parameter resolves T", []() {
        const std::string head = std::string(kListInterface) + "function eat(List<Apple> xs): void {\n";
        auto items = completeReceiverMidEdit("file:///test/g_list_get.mt",
            head + "    xs.get(0).crunch();\n}\n", head + "    xs.get(0).|\n}\n");
        require(isAppleList(items), "xs.get(0) is an Apple: crunch() expected");
    });

    harness.addTest("MYT-428 a for-each Box<Apple> variable substitutes its own T", []() {
        const std::string head = std::string(kBoxClass) +
            "function open(Box<Apple>[] boxes): void {\n"
            "    for (Box<Apple> b : boxes) {\n";
        const std::string tail = "    }\n}\n";
        auto items = completeReceiverMidEdit("file:///test/g_foreach_box.mt",
            head + "        b.get().crunch();\n" + tail, head + "        b.get().|\n" + tail);
        require(isAppleList(items), "b.get() is an Apple: crunch() expected");
    });

    harness.addTest("MYT-428 array receivers list length only, also from a call", []() {
        auto local = completeReceiverMidEdit("file:///test/g_array_local.mt",
            "Apple[] apples = new Apple[2];\nint n = apples.length;\n",
            "Apple[] apples = new Apple[2];\napples.|\n");
        require(hasItemWithLabel(local, "length") && !hasItemWithLabel(local, "crunch"),
            "Apple[] lists length, not its element's crunch()");

        auto call = completeReceiverMidEdit("file:///test/g_array_call.mt",
            "Holder h = new Holder();\nint n = h.all().length;\n",
            "Holder h = new Holder();\nh.all().|\n");
        require(hasItemWithLabel(call, "length") && !hasItemWithLabel(call, "crunch"),
            "h.all() is an Apple[]: length only");
    });
}

// The empty-vs-general rule and the line-text fallback are unchanged.
void registerMyt428RegressionTests(LspTestHarness& harness) {

    harness.addTest("MYT-428 an untypable call receiver still gives the general list", []() {
        auto items = completeReceiverMidEdit("file:///test/x_unknown_call.mt",
            "int z = 1;\n", "unknownFn().|\n");
        require(hasItemWithLabel(items, "class"), "`)` before the operator: the general list");
    });

    harness.addTest("MYT-428 an unknown identifier receiver gives an empty list", []() {
        auto items = completeReceiverMidEdit("file:///test/x_unknown_name.mt",
            "int z = 1;\n", "missing.|\n");
        require(items.empty(), "an identifier before the operator: no members, no general list");
    });

    harness.addTest("MYT-428 an untypable chain doesn't fall back to a same-named local", []() {
        auto items = completeReceiverMidEdit("file:///test/x_chain_local.mt",
            "Apple apple = new Apple();\n", "Apple apple = new Apple();\nmystery.apple.|\n");
        require(items.empty(), "mystery.apple is untypable; the local `apple` must not answer for it");
    });

    harness.addTest("MYT-428 without a completion parse the line text still completes", []() {
        // An upper-case name at the start of a statement reads as a
        // declaration (StatementTypeDetector), so every CompletionParse
        // variant fails; the MYT-496 line-text path answers from the last
        // good parse.
        const std::string declared = "Apple[] Apples = new Apple[2];\n";
        const auto marked = withCaret(std::string(kReceiverClasses) + declared + "Apples[0].|\n");
        require(!analysis::parseForCompletion(marked.text, marked.caret.line, marked.caret.character),
            "precondition: no completion parse");
        auto items = completeReceiverMidEdit("file:///test/x_no_parse.mt",
            declared + "int n = Apples.length;\n", declared + "Apples[0].|\n");
        require(isAppleList(items), "the last good parse still types Apples[0]");
    });
}

// =====================================================================
// MYT-428 — while the text doesn't parse, member completion types against
// an environment built from the caret's CompletionParse, so classes and
// members written in the current text are seen.
// =====================================================================

void registerMyt428OverlayTests(LspTestHarness& harness) {

    harness.addTest("MYT-428 a never-parsed document sees its own classes", []() {
        const std::string uri = "file:///test/o_never.mt";
        const auto source = withCaret(std::string(kReceiverClasses) + "Holder h = new Holder();\nh.|\n");
        auto docMgr = makeDocManager(uri, source.text);
        CompletionHandler handler(docMgr.get());
        auto items = handler.handleCompletion(uri, source.caret);
        require(hasItemWithLabel(items, "make") && hasItemWithLabel(items, "apple"),
            "Holder is declared in the current text: its members expected");

        const auto* doc = docMgr->getDocument(uri);
        require(doc && !doc->lastParseSucceeded, "precondition: the document never parsed");
        require(doc->environment->getClassRegistry()->findClass("Holder") == nullptr,
            "the completion environment must not leak into the document's");
    });

    harness.addTest("MYT-428 a never-parsed document's Cls:: lists its statics", []() {
        auto items = completeMarked("file:///test/o_never_static.mt",
            std::string(kReceiverClasses) + "Holder::|\n");
        require(hasItemWithLabel(items, "create") && hasItemWithLabel(items, "spare"),
            "Holder's statics from the current text");
    });

    harness.addTest("MYT-428 a member added since the last good parse is listed", []() {
        const std::string uri = "file:///test/o_added.mt";
        const auto broken = withCaret(kDogBarkFetch + "Dog d = new Dog();\nd.|\n");
        auto docMgr = makeDocManager(uri, kDogBark + "Dog d = new Dog();\nd.bark();\n");
        require(docMgr->updateDocument(uri, broken.text, 2) == UpdateResult::Applied, "edit applies");
        CompletionHandler handler(docMgr.get());
        auto items = handler.handleCompletion(uri, broken.caret);
        require(hasItemWithLabel(items, "fetch") && hasItemWithLabel(items, "bark"),
            "the current text's Dog has fetch()");

        auto dog = docMgr->getDocument(uri)->environment->getClassRegistry()->findClass("Dog");
        require(dog && !dog->hasMethod("fetch"),
            "the document keeps the last good parse's Dog");
    });

    harness.addTest("MYT-428 a cut-and-closed parse keeps the members below the caret", []() {
        const std::string head =
            "class Dog {\n"
            "    public function bark(): void {}\n"
            "    public function run(): void {\n";
        const std::string tail =
            "    }\n"
            "    public function fetch(): void {}\n"
            "}\n";
        const std::string broken = head + "        this.|\n" + tail + "function broken( {\n";
        const auto marked = withCaret(broken);
        const auto parse = analysis::parseForCompletion(marked.text, marked.caret.line, marked.caret.character);
        require(parse && parse->variant == analysis::CompletionVariant::CutAndClose,
            "precondition: only CutAndClose parses");

        auto items = completeAfterEdit("file:///test/o_cut.mt", head + "        this.bark();\n" + tail, broken);
        require(hasItemWithLabel(items, "fetch"),
            "fetch() was cut from the parse; the last good Dog still has it");
        require(hasItemWithLabel(items, "bark"), "bark() above the caret");
    });

    harness.addTest("MYT-428 a never-parsed cut-and-closed class still lists what's above the caret", []() {
        auto items = completeMarked("file:///test/o_cut_never.mt",
            "class Dog {\n"
            "    public function bark(): void {}\n"
            "    public function run(): void {\n"
            "        this.|\n"
            "    }\n"
            "}\n"
            "function broken( {\n");
        require(hasItemWithLabel(items, "bark") && hasItemWithLabel(items, "run"),
            "the cut Dog's members above the caret");
    });

    harness.addTest("MYT-428 Lombok members of a class in the current text are listed", []() {
        auto items = completeMarked("file:///test/o_lombok.mt",
            "@Getter\n"
            "class Person {\n"
            "    private int age;\n"
            "}\n"
            "Person p = new Person();\n"
            "p.|\n");
        require(hasItemWithLabel(items, "getAge"), "the synthesized getAge() of the current text's Person");
    });
}

// MYT-428 AC — getMembersOfType(type, typeArgs, isStatic, enclosingClass).
const char* kVaultClass =
    "class Vault {\n"
    "    private int secret;\n"
    "    public static int count;\n"
    "    public function open(): void {}\n"
    "    public static function build(): Vault { return new Vault(); }\n"
    "}\n";

void registerMyt428MembersOfTypeTests(LspTestHarness& harness) {

    harness.addTest("MYT-428 getMembersOfType binds typeArgs, keeps spelled arguments", []() {
        const std::string uri = "file:///test/m_generic.mt";
        auto docMgr = makeDocManager(uri, std::string(kAppleClass) + kBoxClass);
        MemberCompletionProvider provider(docMgr.get());
        auto bound = provider.getMembersOfType(uri, "Box<T>", {{"T", "Apple"}}, false, "");
        require(detailContains(findItemWithLabel(bound, "get"), "Box.get(): Apple"), "T bound by typeArgs");
        auto spelled = provider.getMembersOfType(uri, "Box<Apple>", {}, false, "");
        require(detailContains(findItemWithLabel(spelled, "get"), "Box.get(): Apple"), "T bound by the spelling");
    });

    harness.addTest("MYT-428 getMembersOfType honours static scope and visibility", []() {
        const std::string uri = "file:///test/m_vault.mt";
        auto docMgr = makeDocManager(uri, kVaultClass);
        MemberCompletionProvider provider(docMgr.get());
        auto statics = provider.getMembersOfType(uri, "Vault", {}, true, "");
        require(hasItemWithLabel(statics, "build") && hasItemWithLabel(statics, "count"), "statics listed");
        require(!hasItemWithLabel(statics, "open"), "no instance members on a static query");

        auto outside = provider.getMembersOfType(uri, "Vault", {}, false, "");
        require(hasItemWithLabel(outside, "open") && !hasItemWithLabel(outside, "secret"),
            "the private secret is hidden outside Vault");
        auto inside = provider.getMembersOfType(uri, "Vault", {}, false, "Vault");
        require(hasItemWithLabel(inside, "secret"), "the private secret is visible inside Vault");
    });

    harness.addTest("MYT-428 getMembersOfType: arrays list length, unknown types nothing", []() {
        const std::string uri = "file:///test/m_array.mt";
        auto docMgr = makeDocManager(uri, kAppleClass);
        MemberCompletionProvider provider(docMgr.get());
        auto array = provider.getMembersOfType(uri, "Apple[]", {}, false, "");
        require(hasItemWithLabel(array, "length") && !hasItemWithLabel(array, "crunch"), "Apple[]: length only");
        require(provider.getMembersOfType(uri, "Nope", {}, false, "").empty(), "an unknown type has no members");
    });
}

// =====================================================================
// MYT-580 — members added to the standard library by MYT-574/575 are
// offered on interface-typed receivers. The document sits (unsaved) in the
// repository's fixture tree, so its imports resolve against the real
// library in mType/tests/testFiles/lib.
// =====================================================================
// completeAgainstStdlib lives in CompletionTestHelpers.hpp (MYT-555 shares it).

void registerMyt580StdlibMemberTests(LspTestHarness& harness) {
    harness.addTest("MYT-580 List<Int> receiver offers isEmpty, forEach, stream and sort", []() {
        auto items = completeAgainstStdlib(
            "import * from \"../../lib/collections/ArrayList.mt\";\n"   // 0
            "import * from \"../../lib/interfaces/List.mt\";\n"         // 1
            "import * from \"../../lib/primitives/Int.mt\";\n"          // 2
            "List<Int> xs = new ArrayList<Int>();\n"                   // 3
            "xs.isEmpty();\n",                                         // 4
            {4, 3});
        for (const char* name : {"isEmpty", "forEach", "removeIf", "stream", "sort", "firstOrNull"}) {
            require(hasItemWithLabel(items, name), std::string("List<Int> should offer ") + name + "()");
        }
    });

    harness.addTest("MYT-580 Map<String, Int> receiver offers getOrDefault, merge and forEachEntry", []() {
        auto items = completeAgainstStdlib(
            "import * from \"../../lib/collections/HashMap.mt\";\n"     // 0
            "import * from \"../../lib/interfaces/Map.mt\";\n"          // 1
            "import * from \"../../lib/primitives/Int.mt\";\n"          // 2
            "import * from \"../../lib/primitives/String.mt\";\n"       // 3
            "Map<String, Int> m = new HashMap<String, Int>();\n"       // 4
            "m.isEmpty();\n",                                          // 5
            {5, 2});
        for (const char* name : {"isEmpty", "getOrDefault", "merge", "computeIfAbsent", "forEachEntry"}) {
            require(hasItemWithLabel(items, name), std::string("Map<String, Int> should offer ") + name + "()");
        }
    });
}

// =====================================================================
// MYT-547 — getClass() is built in for every receiver and returns Class,
// with or without lib/Object.mt (which no longer declares it).
// =====================================================================
void registerMyt547GetClassTests(LspTestHarness& harness) {
    harness.addTest("MYT-547 obj.getClass(). offers Class members", []() {
        auto items = completeAgainstStdlib(
            "import * from \"../../lib/reflect/Class.mt\";\n"         // 0
            "class Plain {\n"                                         // 1
            "}\n"                                                     // 2
            "Plain p = new Plain();\n"                                // 3
            "p.getClass().getName();\n",                              // 4
            {4, 13});
        for (const char* name : {"getName", "isArray", "getSuperclass"}) {
            require(hasItemWithLabel(items, name), std::string("p.getClass(). should offer ") + name + "()");
        }
    });

    harness.addTest("MYT-547 getClass with lib/Object.mt imported is still Object's and typed Class", []() {
        auto members = completeAgainstStdlib(
            "import * from \"../../lib/Object.mt\";\n"                // 0
            "import * from \"../../lib/reflect/Class.mt\";\n"         // 1
            "class Plain {\n"                                         // 2
            "}\n"                                                     // 3
            "Plain p = new Plain();\n"                                // 4
            "p.getClass().getName();\n",                              // 5
            {5, 2});
        require(ownerOf(findItemWithLabel(members, "getClass")) == "Object",
            "getClass() should be listed, owned by Object, although lib/Object.mt does not declare it");
        auto chained = completeAgainstStdlib(
            "import * from \"../../lib/Object.mt\";\n"                // 0
            "import * from \"../../lib/reflect/Class.mt\";\n"         // 1
            "class Plain {\n"                                         // 2
            "}\n"                                                     // 3
            "Plain p = new Plain();\n"                                // 4
            "p.getClass().getName();\n",                              // 5
            {5, 13});
        require(hasItemWithLabel(chained, "getName"), "p.getClass(). should offer getName() with lib/Object.mt");
    });

    harness.addTest("MYT-547 array and interface receivers offer getClass", []() {
        auto arrayItems = completeAgainstStdlib(
            "import * from \"../../lib/reflect/Class.mt\";\n"         // 0
            "int[] a = new int[2];\n"                                 // 1
            "a.getClass().isArray();\n",                              // 2
            {2, 2});
        require(hasItemWithLabel(arrayItems, "getClass") && hasItemWithLabel(arrayItems, "length"),
            "an array receiver should offer getClass() and length");
        require(hasItemWithLabel(arrayItems, "toString") && hasItemWithLabel(arrayItems, "equals"),
            "MYT-723: an array receiver should offer Object's methods");
        auto arrayChained = completeAgainstStdlib(
            "import * from \"../../lib/reflect/Class.mt\";\n"         // 0
            "int[] a = new int[2];\n"                                 // 1
            "a.getClass().isArray();\n",                              // 2
            {2, 13});
        require(hasItemWithLabel(arrayChained, "isArray"), "a.getClass(). should offer isArray()");

        auto ifaceItems = completeAgainstStdlib(
            "import * from \"../../lib/reflect/Class.mt\";\n"         // 0
            "interface Shape {\n"                                     // 1
            "    function area(): int;\n"                             // 2
            "}\n"                                                     // 3
            "class Square implements Shape {\n"                       // 4
            "    public function area(): int { return 4; }\n"         // 5
            "}\n"                                                     // 6
            "Shape s = new Square();\n"                               // 7
            "s.area();\n",                                            // 8
            {8, 2});
        require(hasItemWithLabel(ifaceItems, "area") && hasItemWithLabel(ifaceItems, "getClass"),
            "an interface receiver should offer its methods and getClass()");
        require(hasItemWithLabel(ifaceItems, "toString") && hasItemWithLabel(ifaceItems, "hashCode"),
            "MYT-723: an interface receiver should offer Object's methods");
    });
}

} // anonymous namespace

void CompletionHandlerTestSuite::registerTests(LspTestHarness& harness) {

    // ---------------------------------------------------------------
    // Test 1: Keyword completions on empty prefix
    // ---------------------------------------------------------------
    harness.addTest("keyword completions appear on empty line", []() {
        DocumentManager docMgr;
        const std::string uri = "file:///test/keywords.mt";
        // Single empty line — cursor at (0, 0) with no typed prefix
        docMgr.openDocument(uri, "\n", 1);
        docMgr.parseDocument(uri);

        CompletionHandler handler(&docMgr);
        auto items = handler.handleCompletion(uri, {0, 0});

        require(!items.empty(), "expected non-empty completion list");
        require(hasItemWithLabel(items, "class"),
            "expected 'class' keyword in completions");
        require(hasItemWithLabel(items, "function"),
            "expected 'function' keyword in completions");
        require(hasItemWithLabel(items, "return"),
            "expected 'return' keyword in completions");
        require(hasItemWithLabel(items, "if"),
            "expected 'if' keyword in completions");
    });

    harness.addTest("declaration template snippets appear with snippet format", []() {
        DocumentManager docMgr;
        const std::string uri = "file:///test/templates.mt";
        docMgr.openDocument(uri, "cla", 1);
        docMgr.parseDocument(uri);

        CompletionHandler handler(&docMgr);
        auto items = handler.handleCompletion(uri, {0, 3});

        const auto* item = findItemWithLabel(items, "class template");
        require(item != nullptr, "expected class declaration template completion");
        require(item->kind == static_cast<int>(CompletionItemKind::Snippet),
            "class template should be tagged as a snippet");
        require(item->insertTextFormat.has_value() && *item->insertTextFormat == 2,
            "class template should use LSP snippet insertTextFormat");
        require(item->insertText.has_value()
                && item->insertText->find("${1:Name}") != std::string::npos
                && item->insertText->find("$0") != std::string::npos,
            "class template should include name and final cursor placeholders");
        require(item->textEdit.has_value(),
            "class template should replace the typed prefix");
    });

    harness.addTest("interface and annotation template snippets appear", []() {
        DocumentManager docMgr;
        const std::string uri = "file:///test/templates_more.mt";
        docMgr.openDocument(uri, "\n", 1);
        docMgr.parseDocument(uri);

        CompletionHandler handler(&docMgr);
        auto items = handler.handleCompletion(uri, {0, 0});

        const auto* iface = findItemWithLabel(items, "interface template");
        const auto* annotation = findItemWithLabel(items, "annotation template");
        require(iface != nullptr, "expected interface declaration template completion");
        require(annotation != nullptr, "expected annotation declaration template completion");
        require(iface->kind == static_cast<int>(CompletionItemKind::Snippet),
            "interface template should be tagged as a snippet");
        require(annotation->kind == static_cast<int>(CompletionItemKind::Snippet),
            "annotation template should be tagged as a snippet");
        require(iface->filterText.has_value() && *iface->filterText == "interface",
            "interface template should filter as the interface keyword");
        require(annotation->filterText.has_value() && *annotation->filterText == "annotation",
            "annotation template should filter as the annotation keyword");
    });

    // ---------------------------------------------------------------
    // Test 2: Multiple document-defined symbols all visible in completions
    // ---------------------------------------------------------------
    harness.addTest("multiple classes and functions from document visible", []() {
        DocumentManager docMgr;
        const std::string uri = "file:///test/multi.mt";
        const std::string source = R"(
class Alpha {
    function doAlpha(): void {}
}

class Beta {
    function doBeta(): void {}
}

function helperFn(): void {}

)";
        docMgr.openDocument(uri, source, 1);
        docMgr.parseDocument(uri);

        CompletionHandler handler(&docMgr);
        // Cursor at the blank line at end
        auto items = handler.handleCompletion(uri, {10, 0});

        require(hasItemWithLabel(items, "Alpha"),
            "expected 'Alpha' class in completions");
        require(hasItemWithLabel(items, "Beta"),
            "expected 'Beta' class in completions");
        require(hasItemWithLabel(items, "helperFn"),
            "expected 'helperFn' function in completions");
    });

    // ---------------------------------------------------------------
    // Test 3: Classification — names tagged with correct CompletionItemKind
    // ---------------------------------------------------------------
    harness.addTest("class and function tagged with correct CompletionItemKind", []() {
        DocumentManager docMgr;
        const std::string uri = "file:///test/classify.mt";
        const std::string source = R"(
class Greeter {
    function greet(): void {}
}

function topLevelFn(): void {}

)";
        docMgr.openDocument(uri, source, 1);
        docMgr.parseDocument(uri);

        CompletionHandler handler(&docMgr);
        // Cursor at the blank line at end — general completions
        auto items = handler.handleCompletion(uri, {6, 0});

        // CompletionItemKind::Class = 7, Function = 3
        require(hasItemWithKind(items, "Greeter", 7),
            "expected 'Greeter' tagged as Class (kind 7)");
        require(hasItemWithKind(items, "topLevelFn", 3),
            "expected 'topLevelFn' tagged as Function (kind 3)");
    });

    // ---------------------------------------------------------------
    // Test 4: Fuzzy filter — 'prnt' keeps 'print' (distance 1, budget 1)
    // ---------------------------------------------------------------
    harness.addTest("fuzzy filter: prnt keeps print", []() {
        DocumentManager docMgr;
        const std::string uri = "file:///test/fuzzy_keep.mt";
        // Type "prnt" — builtin "print" should survive the fuzzy filter
        // (levenshtein("prnt","print") = 1, budget = max(1, 4/3) = 1).
        const std::string source = "prnt";
        docMgr.openDocument(uri, source, 1);
        docMgr.parseDocument(uri);

        CompletionHandler handler(&docMgr);
        auto items = handler.handleCompletion(uri, {0, 4});

        require(hasItemWithLabel(items, "print"),
            "expected 'print' to survive fuzzy filter for prefix 'prnt'");
    });

    // ---------------------------------------------------------------
    // Test 5: Fuzzy filter — 'xyz' drops unrelated items
    // ---------------------------------------------------------------
    harness.addTest("fuzzy filter: xyz drops unrelated completions", []() {
        DocumentManager docMgr;
        const std::string uri = "file:///test/fuzzy_drop.mt";
        const std::string source = "xyz";
        docMgr.openDocument(uri, source, 1);
        docMgr.parseDocument(uri);

        CompletionHandler handler(&docMgr);
        auto items = handler.handleCompletion(uri, {0, 3});

        // With prefix "xyz" (length 3), budget = max(1, 3/3) = 1.
        // No keyword/builtin is within distance 1 of "xyz".
        require(!hasItemWithLabel(items, "class"),
            "expected 'class' to be filtered out for prefix 'xyz'");
        require(!hasItemWithLabel(items, "print"),
            "expected 'print' to be filtered out for prefix 'xyz'");
    });

    harness.addTest("fuzzy filter: case-insensitive typo keeps print", []() {
        DocumentManager docMgr;
        const std::string uri = "file:///test/fuzzy_case.mt";
        docMgr.openDocument(uri, "PRNT", 1);
        docMgr.parseDocument(uri);

        CompletionHandler handler(&docMgr);
        auto items = handler.handleCompletion(uri, {0, 4});

        require(hasItemWithLabel(items, "print"),
            "expected 'print' to survive fuzzy filter for uppercase prefix 'PRNT'");
    });

    // ---------------------------------------------------------------
    // Test 6: Auto-import via WorkspaceSymbolIndex
    // ---------------------------------------------------------------
    harness.addTest("auto-import: workspace class surfaces with import edit", []() {
        DocumentManager docMgr;
        const std::string mainUri = "file:///test/main.mt";
        const std::string libUri  = "file:///test/lib/Helper.mt";

        // Main file: user is typing "Helper"
        const std::string mainSource = "Helper";
        docMgr.openDocument(mainUri, mainSource, 1);
        docMgr.parseDocument(mainUri);

        // Seed WorkspaceSymbolIndex with a class from another file
        auto wsIndex = std::make_shared<analysis::WorkspaceSymbolIndex>();
        const std::string libSource = "class Helper {\n}\n";
        wsIndex->reindexFile(libUri, libSource);

        CompletionHandler handler(&docMgr, wsIndex);
        auto items = handler.handleCompletion(mainUri, {0, 6});

        // Find the auto-import item
        bool foundAutoImport = false;
        for (const auto& item : items) {
            if (item.label == "Helper" && item.detail.has_value()
                && item.detail->find("Auto-import from") == 0) {
                foundAutoImport = true;
                require(!item.additionalTextEdits.empty(),
                    "auto-import item should have additionalTextEdits");
                const std::string& importText =
                    item.additionalTextEdits[0].newText;
                require(importText.find("import") != std::string::npos,
                    "additionalTextEdits should contain an import statement");
                // Lock in the selective brace form + .mt extension so a
                // regression in buildImportInsertEdit / computeImportSpelling
                // surfaces here (Auto-import emits an import the user
                // would actually write by hand).
                require(importText.find("import { Helper }") != std::string::npos,
                    "expected selective brace-form import for 'Helper', got: " + importText);
                require(importText.find(".mt") != std::string::npos,
                    "expected import path to include .mt extension, got: " + importText);
                break;
            }
        }
        require(foundAutoImport,
            "expected auto-import completion item for 'Helper' from workspace index");
    });

    harness.addTest("auto-import: partial prefix surfaces workspace class", []() {
        DocumentManager docMgr;
        const std::string mainUri = "file:///test/main_partial.mt";
        const std::string libUri  = "file:///test/lib/Helper.mt";

        docMgr.openDocument(mainUri, "Hel", 1);
        docMgr.parseDocument(mainUri);

        auto wsIndex = std::make_shared<analysis::WorkspaceSymbolIndex>();
        wsIndex->reindexFile(libUri, "class Helper {\n}\n");

        CompletionHandler handler(&docMgr, wsIndex);
        auto items = handler.handleCompletion(mainUri, {0, 3});
        const auto* item = findAutoImportItem(items, "Helper");

        require(item != nullptr,
            "expected partial prefix 'Hel' to offer auto-import for 'Helper'");
        require(!item->additionalTextEdits.empty(),
            "partial auto-import item should include import edit");
        require(item->textEdit.has_value(),
            "partial auto-import item should replace the typed prefix");
    });

    harness.addTest("auto-import: workspace kind maps to completion kind", []() {
        DocumentManager docMgr;
        const std::string mainUri = "file:///test/kinds.mt";
        docMgr.openDocument(mainUri, "IF", 1);
        docMgr.parseDocument(mainUri);

        auto wsIndex = std::make_shared<analysis::WorkspaceSymbolIndex>();
        wsIndex->reindexFile("file:///test/lib/IFace.mt",
            "interface IFace {\n    function run(): void;\n}\n");
        wsIndex->reindexFile("file:///test/lib/makeThing.mt",
            "function makeThing(): void {}\n");

        CompletionHandler handler(&docMgr, wsIndex);
        auto interfaceItems = handler.handleCompletion(mainUri, {0, 2});
        const auto* iface = findAutoImportItem(interfaceItems, "IFace");
        require(iface != nullptr, "expected interface auto-import item");
        require(iface->kind == static_cast<int>(CompletionItemKind::Interface),
            "auto-imported interface should use Interface completion kind");

        docMgr.updateDocument(mainUri, "make", 2);
        auto functionItems = handler.handleCompletion(mainUri, {0, 4});
        const auto* fn = findAutoImportItem(functionItems, "makeThing");
        require(fn != nullptr, "expected function auto-import item");
        require(fn->kind == static_cast<int>(CompletionItemKind::Function),
            "auto-imported function should use Function completion kind");
    });

    // ---------------------------------------------------------------
    // Test 7: Context narrowing after 'extends'
    // ---------------------------------------------------------------
    harness.addTest("context narrowing: extends shows only classes", []() {
        const std::string uri = "file:///test/extends.mt";
        // Use a valid document. Position cursor right after "extends " on the
        // class declaration line. The textEndsInInheritanceKeyword check only
        // looks at the text before the cursor on that line.
        // "class Child extends Base {}" — cursor after "extends " at col 21.
        auto docMgr = makeDocManager(uri,
            "class Base {}\ninterface IFace {}\nclass Child extends Base {}\n");

        CompletionHandler handler(docMgr.get());
        // Line 2: "class Child extends Base {}" — col 20 is right after "extends "
        auto items = handler.handleCompletion(uri, {2, 20});

        require(!items.empty(), "extends context should return completions");
        require(hasItemWithLabel(items, "Base"),
            "extends context should include class 'Base'");
        require(!hasItemWithLabel(items, "IFace"),
            "extends context should not show interfaces");
    });

    // ---------------------------------------------------------------
    // Test 8: Context narrowing after 'implements'
    // ---------------------------------------------------------------
    harness.addTest("context narrowing: implements shows only interfaces", []() {
        const std::string uri = "file:///test/implements.mt";
        // Interface with a method signature — empty interfaces may not produce
        // an InterfaceNode in the parser.
        auto docMgr = makeDocManager(uri,
            "class Base {}\n"
            "interface IFace {\n    function doIt(): void;\n}\n"
            "class Child implements IFace {\n    function doIt(): void {}\n}\n");

        // Verify IFace actually registered in the interface registry
        auto* doc = docMgr->getDocument(uri);
        require(doc != nullptr && doc->environment != nullptr,
            "precondition: environment must exist");
        auto ifaceReg = doc->environment->getInterfaceRegistry();
        require(ifaceReg != nullptr, "precondition: interface registry must exist");
        const auto& allIfaces = ifaceReg->getAllInterfaces();
        require(allIfaces.count("IFace") > 0,
            "precondition: IFace must be in interface registry, found "
            + std::to_string(allIfaces.size()) + " interfaces");

        CompletionHandler handler(docMgr.get());
        // Line 4: "class Child implements IFace {" — col 22 is right after "implements "
        auto items = handler.handleCompletion(uri, {4, 22});

        require(!items.empty(), "implements context should return completions");
        require(hasItemWithLabel(items, "IFace"),
            "implements context should include interface 'IFace'");
        require(!hasItemWithLabel(items, "Base"),
            "implements context should not show classes");
    });

    // ---------------------------------------------------------------
    // Test 9: Same-file symbol not duplicated by auto-import
    // ---------------------------------------------------------------
    harness.addTest("auto-import: same-file symbol not duplicated", []() {
        const std::string uri = "file:///test/self.mt";
        auto docMgr = makeDocManager(uri, "class MySelf {}\nMySelf");

        auto wsIndex = std::make_shared<analysis::WorkspaceSymbolIndex>();
        wsIndex->reindexFile(uri, "class MySelf {}\n");

        CompletionHandler handler(docMgr.get(), wsIndex);
        auto items = handler.handleCompletion(uri, {1, 6});

        // Count how many items are labeled "MySelf"
        int count = 0;
        for (const auto& item : items) {
            if (item.label == "MySelf") ++count;
        }
        require(count <= 1, "MySelf should not be duplicated by auto-import from same file");
    });

    // ---------------------------------------------------------------
    // Test 10: Name collision suppression
    // ---------------------------------------------------------------
    harness.addTest("auto-import: skips name already in scope", []() {
        const std::string mainUri = "file:///test/main.mt";
        const std::string libUri = "file:///test/lib/Foo.mt";

        // Foo is defined in the current document as a class.
        // First verify that Foo actually shows up in completions (in scope).
        auto docMgr = makeDocManager(mainUri, "class Foo {}\n");
        CompletionHandler plainHandler(docMgr.get());
        auto plainItems = plainHandler.handleCompletion(mainUri, {1, 0});
        require(hasItemWithLabel(plainItems, "Foo"),
            "precondition: 'Foo' must be in scope from the class definition");

        // Now add a workspace index with Foo from another file and type "Foo"
        auto wsIndex = std::make_shared<analysis::WorkspaceSymbolIndex>();
        wsIndex->reindexFile(libUri, "class Foo {}\n");

        // Re-open with typed prefix to trigger auto-import
        docMgr->updateDocument(mainUri, "class Foo {}\nFoo", 2);
        CompletionHandler handler(docMgr.get(), wsIndex);
        auto items = handler.handleCompletion(mainUri, {1, 3});

        // Should not have an auto-import item for Foo since it's already in scope
        bool hasAutoImport = false;
        for (const auto& item : items) {
            if (item.label == "Foo" && item.detail.has_value()
                && item.detail->find("Auto-import") == 0) {
                hasAutoImport = true;
            }
        }
        require(!hasAutoImport,
            "should not offer auto-import for name already in scope");
    });

    // ---------------------------------------------------------------
    // Test 11: Builtin and collection completions present
    // ---------------------------------------------------------------
    harness.addTest("builtin and collection completions appear", []() {
        auto docMgr = makeDocManager("file:///test/builtins.mt", "\n");
        CompletionHandler handler(docMgr.get());
        auto items = handler.handleCompletion("file:///test/builtins.mt", {0, 0});

        require(hasItemWithLabel(items, "print"), "expected 'print' builtin");
        require(hasItemWithLabel(items, "typeof"), "expected 'typeof' builtin");
        require(hasItemWithLabel(items, "List"), "expected 'List' collection");
        require(hasItemWithLabel(items, "HashMap"), "expected 'HashMap' collection");
    });

    harness.addTest("ranking metadata: prefix function sorts before keyword", []() {
        auto docMgr = makeDocManager("file:///test/ranking.mt", "pr");
        CompletionHandler handler(docMgr.get());
        auto items = handler.handleCompletion("file:///test/ranking.mt", {0, 2});

        const auto* printItem = findItemWithLabel(items, "print");
        const auto* privateItem = findItemWithLabel(items, "private");

        require(printItem != nullptr, "expected print completion");
        require(privateItem != nullptr, "expected private completion");
        require(printItem->sortText.has_value(), "print should have sortText");
        require(privateItem->sortText.has_value(), "private should have sortText");
        require(*printItem->sortText < *privateItem->sortText,
            "function completion should sort before keyword completion for same prefix");
        require(printItem->textEdit.has_value(),
            "completion should include replacement edit for typed prefix");
    });

    // ---------------------------------------------------------------
    // Test 12: Member access via dot
    // ---------------------------------------------------------------
    harness.addTest("member access via dot triggers member completions", []() {
        // MYT-427 — the real editor flow: `d.` was just typed, so the buffer
        // no longer parses; the receiver resolves through the completion parse.
        const std::string good =
            "class Dog {\n    public function bark(): void {}\n}\nDog d = new Dog();\nd.bark();\n";
        const std::string broken =
            "class Dog {\n    public function bark(): void {}\n}\nDog d = new Dog();\nd.|\n";
        auto items = completeAfterEdit("file:///test/dot.mt", good, broken);

        require(hasItemWithLabel(items, "bark"), "expected Dog's 'bark' on `d.`");
        require(!hasItemWithLabel(items, "class"), "member access should not show keywords");
    });

    harness.addTest("member access: unknown receiver does not show unrelated members", []() {
        auto docMgr = makeDocManager("file:///test/unknown_member.mt",
            "class Dog {\n    function bark(): void {}\n}\nmissing.bark();\n");
        CompletionHandler handler(docMgr.get());
        auto items = handler.handleCompletion("file:///test/unknown_member.mt", {3, 8});

        require(items.empty(),
            "unknown receiver should not fall back to members from every class");
    });

    harness.addTest("member access: this resolves enclosing class", []() {
        auto docMgr = makeDocManager("file:///test/this_member.mt",
            "class Dog {\n"
            "    function bark(): void {}\n"
            "    function test(): void {\n"
            "        this.bark();\n"
            "    }\n"
            "}\n");
        CompletionHandler handler(docMgr.get());
        auto items = handler.handleCompletion("file:///test/this_member.mt", {3, 13});

        require(hasItemWithLabel(items, "bark"),
            "this. should include members from the enclosing class");
    });

    // ---------------------------------------------------------------
    // Test 12b: Safe navigation (`?.`) triggers member completions exactly
    // like `.` — for both non-nullable and nullable receivers (MYT-374).
    // The receiver extractor must step over the `?` of `?.`.
    // ---------------------------------------------------------------
    harness.addTest("safe navigation: ?. on non-nullable receiver shows members", []() {
        auto docMgr = makeDocManager("file:///test/safenav_nonnull.mt",
            "class Dog {\n"
            "    public function bark(): void {}\n"
            "}\n"
            "Dog d = new Dog();\n"
            "d?.bark();\n");
        CompletionHandler handler(docMgr.get());
        // Line 4: "d?.bark();" — col 3 is right after "d?."
        auto items = handler.handleCompletion("file:///test/safenav_nonnull.mt", {4, 3});

        require(hasItemWithLabel(items, "bark"),
            "safe navigation 'd?.' should offer members of Dog");
        require(!hasItemWithLabel(items, "class"),
            "safe navigation member access should not show keywords");
    });

    harness.addTest("safe navigation: ?. on nullable receiver shows members", []() {
        auto docMgr = makeDocManager("file:///test/safenav_nullable.mt",
            "class Dog {\n"
            "    public function bark(): void {}\n"
            "}\n"
            "Dog? d = new Dog();\n"
            "d?.bark();\n");
        CompletionHandler handler(docMgr.get());
        // Line 4: "d?.bark();" — col 3 is right after "d?."
        auto items = handler.handleCompletion("file:///test/safenav_nullable.mt", {4, 3});

        require(hasItemWithLabel(items, "bark"),
            "safe navigation 'd?.' on a nullable receiver should offer members of Dog");
    });

    // ---------------------------------------------------------------
    // Test 13: Static access via ::
    // ---------------------------------------------------------------
    harness.addTest("static access via :: returns class members", []() {
        auto docMgr = makeDocManager("file:///test/static.mt",
            "class MathUtil {\n    static function add(a: int, b: int): int { return a + b; }\n}\nMathUtil::");
        CompletionHandler handler(docMgr.get());
        auto items = handler.handleCompletion("file:///test/static.mt", {3, 10});

        // Should return static members of MathUtil, not keywords
        if (!items.empty()) {
            require(!hasItemWithLabel(items, "class"),
                ":: access should not show keywords");
        }
    });

    // ---------------------------------------------------------------
    // Test 14: Lombok synthesis — DocumentManager runs LombokSynthesisPass
    // on the parsed AST, so @Getter/@Setter accessors are visible to
    // member completion even though the LSP doesn't run the full optimizer.
    // ---------------------------------------------------------------
    harness.addTest("lombok: @Getter/@Setter accessors appear on this.", []() {
        auto docMgr = makeDocManager("file:///test/lombok_getter.mt",
            "@Getter\n"
            "@Setter\n"
            "class Person {\n"
            "    private string name;\n"
            "    private int age;\n"
            "    function probe(): void {\n"
            "        this.toString();\n"
            "    }\n"
            "}\n");
        CompletionHandler handler(docMgr.get());
        // Line 6: "        this.toString();" — col 13 is right after "this."
        auto items = handler.handleCompletion("file:///test/lombok_getter.mt", {6, 13});

        require(hasItemWithLabel(items, "getName"),
            "expected synthesized getName() from @Getter");
        require(hasItemWithLabel(items, "getAge"),
            "expected synthesized getAge() from @Getter");
        require(hasItemWithLabel(items, "setName"),
            "expected synthesized setName() from @Setter");
        require(hasItemWithLabel(items, "setAge"),
            "expected synthesized setAge() from @Setter");
    });

    // MYT-728 — generic classes get their generated members too.
    harness.addTest("MYT-728 lombok: members of a generic class", []() {
        auto docMgr = makeDocManager("file:///test/lombok_generic.mt",
            "class Apple { }\n"
            "@Data\n"
            "@Builder\n"
            "class Box<T> {\n"
            "    private T item;\n"
            "}\n"
            "Box<Apple> box = new Box<Apple>();\n"
            "box.toString();\n"
            "Box::builder<Apple>().build();\n");
        CompletionHandler handler(docMgr.get());
        auto members = handler.handleCompletion("file:///test/lombok_generic.mt", {7, 4});
        require(hasItemWithLabel(members, "getItem"), "expected getItem() on Box<Apple>");
        require(hasItemWithLabel(members, "setItem"), "expected setItem() on Box<Apple>");

        auto steps = handler.handleCompletion("file:///test/lombok_generic.mt", {8, 22});
        require(hasItemWithLabel(steps, "item"), "expected the builder's item()");
        require(hasItemWithLabel(steps, "build"), "expected the builder's build()");
    });

    // ---------------------------------------------------------------
    // Test 15: Lombok @Data — getters, setters, and toString all appear.
    // ---------------------------------------------------------------
    harness.addTest("lombok: @Data exposes getters/setters/toString", []() {
        auto docMgr = makeDocManager("file:///test/lombok_data.mt",
            "@Data\n"
            "class Account {\n"
            "    private string owner;\n"
            "    function probe(): void {\n"
            "        this.toString();\n"
            "    }\n"
            "}\n");
        CompletionHandler handler(docMgr.get());
        // Line 4: "        this.toString();" — col 13 after "this."
        auto items = handler.handleCompletion("file:///test/lombok_data.mt", {4, 13});

        require(hasItemWithLabel(items, "getOwner"),
            "expected @Data to expose getOwner()");
        require(hasItemWithLabel(items, "setOwner"),
            "expected @Data to expose setOwner()");
        require(hasItemWithLabel(items, "toString"),
            "expected @Data to expose toString()");
        // MYT-425 — Object.toString() is now listed too; the synthesized
        // override must collapse it, owned by the class.
        require(countLabel(items, "toString") == 1,
            "@Data toString() and Object.toString() should be listed once");
        require(ownerOf(findItemWithLabel(items, "toString")) == "Account",
            "the synthesized toString() override should own the item");
    });

    // ---------------------------------------------------------------
    // Test 16: Lombok @Builder — static builder() factory appears on ::
    // ---------------------------------------------------------------
    harness.addTest("lombok: @Builder static builder() appears on ::", []() {
        auto docMgr = makeDocManager("file:///test/lombok_builder.mt",
            "@Builder\n"
            "class Config {\n"
            "    private int port;\n"
            "    private string host;\n"
            "}\n"
            "Config::builder();\n");
        CompletionHandler handler(docMgr.get());
        // Line 5: "Config::builder();" — col 8 is right after "Config::"
        auto items = handler.handleCompletion("file:///test/lombok_builder.mt", {5, 8});

        require(hasItemWithLabel(items, "builder"),
            "expected synthesized static builder() factory from @Builder");
    });

    // ---------------------------------------------------------------
    // Test 16b: @Builder companion class is a registered, completable symbol.
    // ---------------------------------------------------------------
    harness.addTest("lombok: @Builder companion class surfaces as a symbol", []() {
        // Trailing blank line keeps the document fully parseable (a bare
        // partial identifier would be a parse error, dropping the document
        // environment that holds the synthesized class). Empty-prefix
        // completion on the blank line lists all visible classes.
        auto docMgr = makeDocManager("file:///test/lombok_builder_sym.mt",
            "@Builder\n"
            "class Config {\n"
            "    private int port;\n"
            "}\n"
            "\n");
        CompletionHandler handler(docMgr.get());
        // Line 4: blank line — general completion includes visible classes.
        auto items = handler.handleCompletion("file:///test/lombok_builder_sym.mt", {4, 0});

        require(hasItemWithLabel(items, "ConfigBuilder"),
            "expected synthesized companion 'ConfigBuilder' class to be a known symbol");
    });

    // ---------------------------------------------------------------
    // Test 16c: fluent setters + build() appear on the companion builder type.
    // ---------------------------------------------------------------
    harness.addTest("lombok: builder companion exposes fluent setters + build()", []() {
        auto docMgr = makeDocManager("file:///test/lombok_builder_members.mt",
            "@Builder\n"
            "class Config {\n"
            "    private int port;\n"
            "    private string host;\n"
            "}\n"
            "ConfigBuilder bldr = Config::builder();\n"
            "bldr.build();\n");
        CompletionHandler handler(docMgr.get());
        // Line 6: "bldr.build();" — col 5 is right after "bldr."
        auto items = handler.handleCompletion("file:///test/lombok_builder_members.mt", {6, 5});

        require(hasItemWithLabel(items, "build"),
            "expected build() on the synthesized builder");
        require(hasItemWithLabel(items, "port"),
            "expected fluent setter 'port' on the synthesized builder");
        require(hasItemWithLabel(items, "host"),
            "expected fluent setter 'host' on the synthesized builder");
    });

    // ---------------------------------------------------------------
    // Test 18 (MYT-424): `@Ov` offers the built-in Override annotation.
    // The editor now fires `@` as a trigger character, so this is the
    // request it sends after `@` + typing.
    // ---------------------------------------------------------------
    harness.addTest("annotation: @Ov offers Override", []() {
        auto docMgr = makeDocManager("file:///test/annotation.mt", "@Ov\n");
        CompletionHandler handler(docMgr.get());
        auto items = handler.handleCompletion("file:///test/annotation.mt", {0, 3});

        require(hasItemWithLabel(items, "Override"),
            "expected the built-in Override annotation after '@Ov'");
        require(!hasItemWithLabel(items, "class"),
            "annotation completion should not list keywords");
    });

    // MYT-425 — hierarchy-aware member completion.
    registerInheritedMemberTests(harness);
    registerInterfaceMemberTests(harness);
    registerVisibilityTests(harness);
    registerResolveTests(harness);

    // MYT-496 — receiver generics, arrays, chained receivers.
    registerReceiverGenericTests(harness);
    registerChainedReceiverTests(harness);
    registerResolveVisibilityTests(harness);

    // MYT-497 — bare field receivers, own-before-inherited ranking.
    registerMyt497Tests(harness);

    // MYT-426 — fresh members after an imported file changes.
    registerImportFreshnessTests(harness);

    // MYT-428 — receivers from the completion parse, generics, the
    // current-text environment, getMembersOfType.
    registerMyt428ReceiverTests(harness);
    registerMyt428GenericTests(harness);
    registerMyt428RegressionTests(harness);
    registerMyt428OverlayTests(harness);
    registerMyt428MembersOfTypeTests(harness);

    // MYT-533 — the MYT-428 follow-ups.
    registerMyt533CompletionTests(harness);

    // MYT-535 — member completion after a lexer error.
    registerMyt535CompletionTests(harness);

    // MYT-580 — new standard-library members on interface receivers.
    registerMyt580StdlibMemberTests(harness);
    registerMyt547GetClassTests(harness);
    registerMyt555CompletionTests(harness);
    registerMyt556CompletionTests(harness);
    registerMyt718CompletionTests(harness);
    registerMyt724CompletionTests(harness);
    registerMyt744CompletionTests(harness);

    harness.addTest("MYT-749 members of an element that may be null", []() {
        const std::string head =
            "class Apple { public function peel(): void {} }\n"
            "class Box<T> { public T item; public constructor(T item) { this.item = item; } }\n"
            "Apple?[] all = new Apple?[2];\n"
            "Apple[]?[] rows = [[new Apple()], null];\n"
            "Box<Apple?[]> box = new Box<Apple?[]>(all);\n";
        for (const std::string receiver : {"all[0]?", "rows[0][0]", "box.item[0]?", "rows[0]"})
        {
            const auto items = completeMarked("file:///myt749.mt", head + receiver + ".|hashCode();\n");
            require(hasItemWithLabel(items, "peel") == (receiver != "rows[0]"), receiver + ": members of Apple");
        }
        const auto items = completeMarked("file:///myt749.mt",
                                          head + "for (Apple? one : all) { if (one != null) { one.|hashCode(); } }\n");
        require(hasItemWithLabel(items, "peel"), "the loop variable is an Apple");
    });
}

} // namespace mtype::lsp::test
