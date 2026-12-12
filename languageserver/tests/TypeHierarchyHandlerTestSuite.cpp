#include "TypeHierarchyHandlerTestSuite.hpp"
#include "../src/handlers/TypeHierarchyHandler.hpp"
#include "NavigationFixture.hpp"

namespace mtype::lsp::test {

namespace {

std::vector<std::string> names(const std::vector<TypeHierarchyItem>& items) {
    std::vector<std::string> out;
    for (const auto& item : items) out.push_back(item.name);
    return out;
}

const TypeHierarchyItem* named(const std::vector<TypeHierarchyItem>& items, const std::string& name) {
    for (const auto& item : items) {
        if (item.name == name) return &item;
    }
    return nullptr;
}

// The one item prepare gives at (line, character) of `file`.
TypeHierarchyItem prepared(NavigationFixture& ws, const std::string& file, int line, int character) {
    const std::string uri = ws.open(file);
    TypeHierarchyHandler handler(&ws.docMgr, ws.index);
    const auto items = handler.prepare(uri, {line, character});
    require(items.size() == 1, "expected one item at " + file + ":" + std::to_string(line) + ", got "
        + joinedList(names(items)));
    return items[0];
}

const char* kShapes =
    "interface Shape {\n"                                   // 0
    "}\n"                                                   // 1
    "abstract class Container<T> {\n"                       // 2
    "}\n"                                                   // 3
    "class Item {\n"                                        // 4
    "}\n"                                                   // 5
    "class Box<T> extends Container<T> implements Shape {\n"// 6
    "}\n"                                                   // 7
    "Box<Item> b = new Box<Item>();\n";                     // 8

void registerPrepareTests(LspTestHarness& harness) {
    harness.addTest("prepare on a declaration", []() {
        NavigationFixture ws;
        ws.write("main.mt", kShapes);
        const auto item = prepared(ws, "main.mt", 6, 6);
        require(item.name == "Box" && item.kind == SymbolKind::Class, "Box, a class");
        require(item.detail && *item.detail == "class Box<T>", "detail: " + item.detail.value_or("<none>"));
        require(item.selectionRange.start.line == 6 && item.selectionRange.start.character == 6, "name range");
        require(item.data && (*item.data)["name"] == "Box" && (*item.data)["uri"] == item.uri, "data");
    });

    harness.addTest("prepare on a use, and on an interface", []() {
        NavigationFixture ws;
        ws.write("main.mt", kShapes);
        require(prepared(ws, "main.mt", 8, 1).name == "Box", "Box<Item> b");
        NavigationFixture ws2;
        ws2.write("main.mt", kShapes);
        const auto shape = prepared(ws2, "main.mt", 0, 11);
        require(shape.kind == SymbolKind::Interface && *shape.detail == "interface Shape", "interface item");
    });

    // An import records the file's canonical path; the index keeps the
    // linked spelling the scan walked (as under macOS /var or RUNNER~1 on CI).
    harness.addTest("prepare through a directory link picks the imported declaration", []() {
        NavigationFixture ws;
        if (!ws.rootThroughLink()) {
            std::cout << "         (no directory link here: nothing to check)\n";
            return;
        }
        ws.write("api/I.mt", "interface I {\n}\n");
        ws.write("other/I.mt", "interface I {\n}\n");
        ws.write("main.mt", "import { I } from \"./api/I.mt\";\nI x = null;\n");
        const auto item = prepared(ws, "main.mt", 1, 0);
        require(item.uri == ws.uriOf("api/I.mt"), "the imported I, as the client spells it: " + item.uri);
    });

    harness.addTest("prepare on something that isn't a type gives nothing", []() {
        NavigationFixture ws;
        ws.write("main.mt", "int x = 5;\n");
        const std::string uri = ws.open("main.mt");
        TypeHierarchyHandler handler(&ws.docMgr, ws.index);
        require(handler.prepare(uri, {0, 4}).empty(), "a variable");
        require(handler.prepare("file:///not/open.mt", {0, 0}).empty(), "an unknown document");
    });
}

void registerSupertypeTests(LspTestHarness& harness) {
    harness.addTest("supertypes: extends then implements, detail as written", []() {
        NavigationFixture ws;
        ws.write("main.mt", kShapes);
        const auto box = prepared(ws, "main.mt", 6, 6);
        TypeHierarchyHandler handler(&ws.docMgr, ws.index);
        const auto supers = handler.supertypes(box);
        require(names(supers) == std::vector<std::string>{"Container", "Shape"}, "got " + joinedList(names(supers)));
        require(*supers[0].detail == "Container<T>", "generic clause: " + *supers[0].detail);
    });

    harness.addTest("implicit Object: a root class gets it, interfaces and Object never do", []() {
        NavigationFixture ws;
        ws.write("lib/Object.mt", "class Object {\n}\n");
        ws.write("main.mt", kShapes);
        TypeHierarchyHandler handler(&ws.docMgr, ws.index);
        const auto item = prepared(ws, "main.mt", 4, 6);
        const auto supers = handler.supertypes(item);
        require(names(supers) == std::vector<std::string>{"Object"}, "Item -> Object, got " + joinedList(names(supers)));
        require(*supers[0].detail == "class Object (implicit)", "implicit detail");
        require(handler.supertypes(prepared(ws, "main.mt", 0, 11)).empty(), "an interface doesn't reach Object");
        require(handler.supertypes(supers[0]).empty(), "Object has no supertypes");
        const auto boxSupers = handler.supertypes(prepared(ws, "main.mt", 6, 6));
        require(!named(boxSupers, "Object"), "a class with extends gets its parent, not Object");
    });

    harness.addTest("several Objects in the workspace: each class gets the one it would use", []() {
        NavigationFixture ws;
        ws.write("lib/Object.mt", "class Object {\n}\n");
        ws.write("fixtures/OwnObject.mt", "class Object {\n}\nclass Inner {\n}\n");
        ws.write("main.mt", kShapes);
        TypeHierarchyHandler handler(&ws.docMgr, ws.index);
        const auto itemSupers = handler.supertypes(prepared(ws, "main.mt", 4, 6));
        require(itemSupers.size() == 1 && fileAndLine(itemSupers[0].uri, 0) == "Object.mt:0",
            "Item -> the stdlib's Object only, got " + joinedList(names(itemSupers)));
        const auto innerSupers = handler.supertypes(prepared(ws, "fixtures/OwnObject.mt", 2, 6));
        require(innerSupers.size() == 1 && fileAndLine(innerSupers[0].uri, 0) == "OwnObject.mt:0",
            "Inner -> its own file's Object");
        const auto stdlibSubs = names(handler.subtypes(itemSupers[0]));
        require(std::find(stdlibSubs.begin(), stdlibSubs.end(), "Inner") == stdlibSubs.end()
                && std::find(stdlibSubs.begin(), stdlibSubs.end(), "Item") != stdlibSubs.end(),
            "the stdlib Object's subtypes: " + joinedList(stdlibSubs));
    });

    harness.addTest("prepare on an alias, and the likeliest declaration first", []() {
        NavigationFixture ws;
        ws.write("lib/Object.mt", "class Object {\n}\n");
        ws.write("fixtures/OwnObject.mt", "class Object {\n}\n");
        ws.write("api/Shape.mt", "interface Shape {\n}\n");
        ws.write("main.mt", "import { Shape as Sh } from \"./api/Shape.mt\";\nSh s = null;\nObject o = null;\n");
        require(prepared(ws, "main.mt", 1, 1).name == "Shape", "the alias names Shape");
        const std::string uri = ws.open("main.mt");
        TypeHierarchyHandler handler(&ws.docMgr, ws.index);
        const auto objects = handler.prepare(uri, {2, 2});
        require(!objects.empty() && fileAndLine(objects[0].uri, 0) == "Object.mt:0",
            "an unimported Object: the stdlib's first");
    });

    harness.addTest("without an Object in the workspace a root class has no supertypes", []() {
        NavigationFixture ws;
        ws.write("main.mt", kShapes);
        TypeHierarchyHandler handler(&ws.docMgr, ws.index);
        require(handler.supertypes(prepared(ws, "main.mt", 4, 6)).empty(), "Item");
    });
}

void registerSubtypeTests(LspTestHarness& harness) {
    harness.addTest("subtypes, and Object's are the root classes", []() {
        NavigationFixture ws;
        ws.write("lib/Object.mt", "class Object {\n}\n");
        ws.write("main.mt", kShapes);
        TypeHierarchyHandler handler(&ws.docMgr, ws.index);
        require(names(handler.subtypes(prepared(ws, "main.mt", 2, 16))) == std::vector<std::string>{"Box"},
            "Container -> Box");
        require(names(handler.subtypes(prepared(ws, "main.mt", 0, 11))) == std::vector<std::string>{"Box"},
            "Shape -> Box");
        const auto object = handler.supertypes(prepared(ws, "main.mt", 4, 6));
        require(object.size() == 1, "Object item");
        requireSameSet(names(handler.subtypes(object[0])), {"Container", "Item"}, "Object's subtypes");
    });

    harness.addTest("data survives a JSON round trip and picks the right same-named type", []() {
        NavigationFixture ws;
        ws.write("a/Base.mt", "class BaseA {\n}\n");
        ws.write("b/Base.mt", "class BaseB {\n}\n");
        ws.write("a/Node.mt", "import { BaseA } from \"./Base.mt\";\nclass Node extends BaseA {\n}\n");
        ws.write("b/Node.mt", "import { BaseB } from \"./Base.mt\";\nclass Node extends BaseB {\n}\n");
        const auto item = prepared(ws, "b/Node.mt", 1, 6);
        const auto echoed = item.toJson().get<TypeHierarchyItem>();
        TypeHierarchyHandler handler(&ws.docMgr, ws.index);
        require(names(handler.supertypes(echoed)) == std::vector<std::string>{"BaseB"}, "b/Node -> BaseB");

        auto other = echoed;
        other.data = json{{"kind", "class"}, {"name", "Node"}, {"uri", ws.uriOf("a/Node.mt")}};
        require(names(handler.supertypes(other)) == std::vector<std::string>{"BaseA"}, "data.uri picks a/Node");
    });
}

} // namespace

void TypeHierarchyHandlerTestSuite::registerTests(LspTestHarness& harness) {
    registerPrepareTests(harness);
    registerSupertypeTests(harness);
    registerSubtypeTests(harness);
}

} // namespace mtype::lsp::test
