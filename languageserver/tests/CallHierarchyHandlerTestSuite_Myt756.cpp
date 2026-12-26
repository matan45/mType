#include "CallHierarchyHandlerTestSuite.hpp"
#include "../src/handlers/CallHierarchyHandler.hpp"
#include "NavigationFixture.hpp"

#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

// "file:line name xN": where an item is and how many calls it stands for.
std::string described(const CallHierarchyItem& item, std::size_t calls) {
    return fileAndLine(item.uri, item.selectionRange.start.line) + " " + item.name + " x" + std::to_string(calls);
}

std::vector<std::string> callersOf(CallHierarchyHandler& handler, const CallHierarchyItem& item) {
    std::vector<std::string> out;
    for (const auto& call : handler.handleIncoming(item)) out.push_back(described(call.from, call.fromRanges.size()));
    return out;
}

std::vector<std::string> calleesOf(CallHierarchyHandler& handler, const CallHierarchyItem& item) {
    std::vector<std::string> out;
    for (const auto& call : handler.handleOutgoing(item)) out.push_back(described(call.to, call.fromRanges.size()));
    return out;
}

CallHierarchyItem preparedAt(CallHierarchyHandler& handler, const std::string& uri, const Position& at) {
    const auto items = handler.handlePrepare(uri, at);
    require(items.size() == 1, "expected one item, got " + std::to_string(items.size()));
    return items.front();
}

} // namespace

void registerMyt756CallHierarchyHandlerTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 callers and callees in closed files", []() {
        NavigationFixture f;
        f.write("util.mt",
            "function base(): int { return 1; }\n"         // 0
            "function helper(): int { return base(); }\n"); // 1
        f.write("Job.mt",
            "import { helper } from \"./util.mt\";\n"      // 0
            "class Job {\n"                                // 1
            "    public constructor() { helper(); }\n"     // 2
            "    public function run(): int {\n"           // 3
            "        return helper() + helper();\n"        // 4
            "    }\n"                                      // 5
            "}\n");                                        // 6
        f.write("one.mt",
            "import { helper } from \"./util.mt\";\n"
            "function start(): void { helper(); }\n"
            "helper();\n");                                // no callable around it
        f.write("two.mt", "import { helper } from \"./util.mt\";\nfunction start(): void { helper(); }\n");
        const std::string job = f.open("Job.mt");
        CallHierarchyHandler handler(&f.docMgr, f.index);

        const auto run = preparedAt(handler, job, {3, 22});
        requireSameSet(calleesOf(handler, run), {"util.mt:1 helper x2"}, "callees of run");
        const auto helper = preparedAt(handler, job, {4, 17});
        require(helper.uri == f.uriOf("util.mt"), "helper is in util.mt, got " + helper.uri);
        requireSameSet(calleesOf(handler, helper), {"util.mt:0 base x1"}, "callees of helper");
        requireSameSet(callersOf(handler, helper),
            {"Job.mt:2 Job x1", "Job.mt:3 run x2", "one.mt:1 start x1", "two.mt:1 start x1"}, "callers of helper");
        require(f.docMgr.getAllOpenUris() == std::vector<std::string>{job}, "a file stayed loaded");
    });

    harness.addTest("MYT-756 a call through an interface is a call of its implementations", []() {
        NavigationFixture f;
        f.write("Shape.mt", "interface Shape {\n    function area(): int;\n}\n");
        f.write("Square.mt",
            "import { Shape } from \"./Shape.mt\";\n"      // 0
            "class Square implements Shape {\n"            // 1
            "    @Override\n"                              // 2
            "    public function area(): int { return 4; }\n"  // 3
            "}\n");                                        // 4
        f.write("Lot.mt", "class Lot {\n    public function area(): int { return 9; }\n}\n");
        f.write("use.mt",
            "import { Shape } from \"./Shape.mt\";\n"      // 0
            "import { Lot } from \"./Lot.mt\";\n"          // 1
            "function first(Shape s): int { return s.area(); }\n"  // 2
            "function second(Lot l): int { return l.area(); }\n");  // 3
        const std::string square = f.open("Square.mt");
        CallHierarchyHandler handler(&f.docMgr, f.index);
        requireSameSet(callersOf(handler, preparedAt(handler, square, {3, 21})), {"use.mt:2 first x1"},
                       "callers of Square.area");

        const std::string use = f.uriOf("use.mt");
        f.docMgr.openDocument(use, f.files.at("use.mt"), 1);
        const auto signature = preparedAt(handler, use, {2, 42});
        require(described(signature, 0) == "Shape.mt:1 area x0", "got " + described(signature, 0));
        requireSameSet(callersOf(handler, signature), {"use.mt:2 first x1"}, "callers of Shape.area");
    });

    harness.addTest("MYT-756 a call is found at its name, not at another call of that name", []() {
        const std::string source =
            "class A { public function go(): void {} }\n"    // 0
            "class B { public function go(): void {} }\n"    // 1
            "function f(A a, B b): void {\n"                 // 2
            "    a.go(); b.go();\n"                          // 3 ('go' 6-8, 14-16)
            "}\n";                                           // 4
        NavigationFixture f;
        f.write("main.mt", source);
        const std::string uri = f.open("main.mt");
        CallHierarchyHandler handler(&f.docMgr, f.index);
        require(preparedAt(handler, uri, {3, 7}).selectionRange.start.line == 0, "a.go() is A's");
        const auto second = preparedAt(handler, uri, {3, 15});
        require(second.selectionRange.start.line == 1 && second.selectionRange.start.character == 26, "b.go() is B's");
        requireSameSet(callersOf(handler, second), {"main.mt:2 f x1"}, "callers of B.go");
    });

    harness.addTest("MYT-756 super.get() is no call of the method that overrides get()", []() {
        NavigationFixture f;
        f.write("base.mt", "class Base {\n    public function get(): int { return 1; }\n}\n");
        f.write("main.mt",
            "import * from \"./base.mt\";\n"                                                  // 0
            "class Sub extends Base {\n"                                                       // 1
            "    @Override\n"                                                                  // 2
            "    public function get(): int { return super.get() + 1; }\n"                     // 3
            "    public function both(): int { return this.get() + super.get(); }\n"           // 4
            "}\n");                                                                            // 5
        const std::string uri = f.open("main.mt");
        CallHierarchyHandler handler(&f.docMgr, f.index);
        requireSameSet(callersOf(handler, preparedAt(handler, uri, {3, 21})), {"main.mt:4 both x1"}, "callers of Sub.get");
        const auto inherited = preparedAt(handler, uri, {3, 48});  // on super.get()
        require(described(inherited, 0) == "base.mt:1 get x0", "got " + described(inherited, 0));
        requireSameSet(callersOf(handler, inherited), {"main.mt:3 get x1", "main.mt:4 both x1"}, "callers of Base.get");

        // Without the import only the names in the workspace tell what `super` is.
        f.docMgr.updateDocument(uri, f.files.at("main.mt").substr(f.files.at("main.mt").find('\n')), 2);
        f.docMgr.openDocument(f.uriOf("base.mt"), f.files.at("base.mt"), 1);
        requireSameSet(callersOf(handler, preparedAt(handler, uri, {3, 21})), {"main.mt:4 both x1"},
                       "callers of Sub.get without the import");
    });
}

} // namespace mtype::lsp::test
