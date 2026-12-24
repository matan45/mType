// MYT-594 — the "Implement interface methods" quick fix does not offer stubs
// for methods the class inherits from a base class, the same rule as the
// missing-interface-method diagnostic. A concrete class whose only provider is
// an inherited abstract method is still offered the stub.

#include "CodeActionHandlerTestSuite.hpp"

#include "../src/handlers/CodeActionHandler.hpp"
#include "../src/DocumentManager.hpp"
#include "../src/utils/LSPTypes.hpp"
#include "TestFixtures.hpp"

#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

// Actions offered on `line` of a single-document source.
std::vector<CodeAction> actionsAt(const std::string& uri, const std::string& src, int line) {
    auto docMgr = makeDocManager(uri, src);
    CodeActionHandler handler(docMgr.get());
    return handler.handleCodeAction(uri, Range{{line, 0}, {line, 60}}, {});
}

// newText of the "Implement interface methods" action, or "" when not offered.
std::string implementEdits(const std::vector<CodeAction>& actions, bool& offered) {
    offered = false;
    std::string all;
    for (const auto& action : actions) {
        if (action.title.find("Implement interface methods") == std::string::npos) continue;
        offered = true;
        if (!action.edit.has_value()) continue;
        for (const auto& [uri, edits] : action.edit->changes) {
            (void)uri;
            for (const auto& edit : edits) all += edit.newText;
        }
    }
    return all;
}

} // namespace

void registerMyt594CodeActionTests(LspTestHarness& harness) {
    harness.addTest("MYT-594 implement interface: inherited methods are not stubbed", []() {
        const auto actions = actionsAt("file:///myt594_qf_partial.mt",
            "interface Named {\n"                                   // 0
            "    function name(): string;\n"                        // 1
            "}\n"                                                   // 2
            "interface Shape extends Named {\n"                     // 3
            "    function area(): int;\n"                           // 4
            "}\n"                                                   // 5
            "class Base {\n"                                        // 6
            "    public function area(): int { return 1; }\n"       // 7
            "}\n"                                                   // 8
            "class Sq extends Base implements Shape {\n"            // 9
            "}\n",                                                  // 10
            9);
        bool offered = false;
        const std::string edits = implementEdits(actions, offered);
        require(offered, "name() is missing, so the action must be offered");
        require(edits.find("name(): string") != std::string::npos,
            "the stub for the missing name() is generated, got: " + edits);
        require(edits.find("area(") == std::string::npos,
            "area() is inherited from Base and must not be stubbed, got: " + edits);
    });

    harness.addTest("MYT-594 implement interface: no action when every method is inherited", []() {
        const auto actions = actionsAt("file:///myt594_qf_all_inherited.mt",
            "interface Runnable {\n"                                // 0
            "    function run(): void;\n"                           // 1
            "}\n"                                                   // 2
            "class A {\n"                                           // 3
            "    public function run(): void {}\n"                  // 4
            "}\n"                                                   // 5
            "class B extends A implements Runnable {\n"             // 6
            "}\n",                                                  // 7
            6);
        bool offered = false;
        implementEdits(actions, offered);
        require(!offered, "run() is inherited from A; nothing to implement");
    });

    harness.addTest("MYT-594 implement interface: an abstract provider still gets a stub", []() {
        const auto actions = actionsAt("file:///myt594_qf_abstract.mt",
            "interface Sized {\n"                                   // 0
            "    function size(): int;\n"                           // 1
            "}\n"                                                   // 2
            "abstract class AB {\n"                                 // 3
            "    public abstract function size(): int;\n"           // 4
            "}\n"                                                   // 5
            "class Leaf extends AB implements Sized {\n"            // 6
            "}\n",                                                  // 7
            6);
        bool offered = false;
        const std::string edits = implementEdits(actions, offered);
        require(offered && edits.find("size(): int") != std::string::npos,
            "concrete Leaf only inherits an abstract size(), so it is stubbed, got: " + edits);
    });

    harness.addTest("MYT-594 implement interface: Object methods are not stubbed", []() {
        const auto actions = actionsAt("file:///myt594_qf_object.mt",
            "interface Printable {\n"                               // 0
            "    function toString(): string;\n"                    // 1
            "}\n"                                                   // 2
            "class P implements Printable {\n"                      // 3
            "}\n",                                                  // 4
            3);
        bool offered = false;
        implementEdits(actions, offered);
        require(!offered, "toString() is inherited from Object; nothing to implement");
    });

    harness.addTest("MYT-742 implement interface: nullability and renamed type parameters", []() {
        const std::string sink =
            "class Apple {}\n"                                      // 0
            "interface Sink<T> {\n"                                 // 1
            "    function take(T x): T?;\n"                         // 2
            "    function <A> same(A a): A;\n"                      // 3
            "}\n";                                                  // 4
        bool offered = false;
        implementEdits(actionsAt("file:///myt742_qf_wide.mt", sink +
            "class Wide implements Sink<Apple> {\n"                 // 5
            "    public function take(Apple? x): Apple { return new Apple(); }\n"
            "    public function <B> same(B b): B { return b; }\n"
            "}\n", 5), offered);
        require(!offered, "both methods are there; a second take(Apple) could not stand beside take(Apple?)");

        const std::string edits = implementEdits(actionsAt("file:///myt742_qf_null.mt", sink +
            "class Empty implements Sink<Apple> {\n"                // 5
            "    public function <B> same(B b): B { return b; }\n"
            "}\n", 5), offered);
        require(offered && edits.find("take(Apple x): Apple?") != std::string::npos,
            "the stub keeps the `?` of the interface, got: " + edits);
    });
}

} // namespace mtype::lsp::test
