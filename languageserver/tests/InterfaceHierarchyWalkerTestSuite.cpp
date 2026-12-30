#include "InterfaceHierarchyWalkerTestSuite.hpp"
#include "../src/DocumentManager.hpp"
#include "../src/analysis/InterfaceHierarchyWalker.hpp"
#include "TestFixtures.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

const char* kHierarchySource =
    "interface A {\n"
    "    function a(): void;\n"
    "}\n"
    "interface B extends A {\n"
    "    function b(): void;\n"
    "}\n"
    "interface C extends B {\n"
    "    function c(): void;\n"
    "}\n"
    "interface L extends A {\n"
    "    function l(): void;\n"
    "}\n"
    "interface D extends C, L {\n"
    "    function d(): void;\n"
    "}\n"
    "class Impl {\n"
    "    public function get(): Impl {\n"
    "        return this;\n"
    "    }\n"
    "}\n"
    "interface P<T> {\n"
    "    function get(): T;\n"
    "}\n"
    "interface Q extends P<Impl> {\n"
    "    function q(): void;\n"
    "}\n";

std::vector<std::string> collectVisitOrder(
    const std::string& root,
    const std::shared_ptr<environment::Environment>& env) {
    std::vector<std::string> order;
    ::types::TypeSubstitutionService subst;
    analysis::walkInterfaceHierarchy(
        root, env->getInterfaceRegistry(), subst,
        [&](const auto& iface, const auto& /*substitutions*/) {
            order.push_back(iface.getName());
        });
    return order;
}

int firstIndexOf(const std::vector<std::string>& order, const std::string& name) {
    auto it = std::find(order.begin(), order.end(), name);
    return it == order.end() ? -1 : static_cast<int>(it - order.begin());
}

} // namespace

void InterfaceHierarchyWalkerTestSuite::registerTests(LspTestHarness& harness) {

    harness.addTest("linear chain visits parents before the root", []() {
        auto docMgr = makeDocManager("file:///t.mt", kHierarchySource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        auto order = collectVisitOrder("C", doc->environment);
        int a = firstIndexOf(order, "A");
        int b = firstIndexOf(order, "B");
        int c = firstIndexOf(order, "C");
        require(a >= 0 && b >= 0 && c >= 0,
            "expected A, B, C all visited from root C");
        require(a < b && b < c,
            "expected parent-before-child order A < B < C");
    });

    harness.addTest("two-level chain visits exactly parent then child", []() {
        auto docMgr = makeDocManager("file:///t.mt", kHierarchySource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        auto order = collectVisitOrder("B", doc->environment);
        require(order.size() == 2, "expected exactly 2 visits from root B, got "
            + std::to_string(order.size()));
        require(order[0] == "A" && order[1] == "B",
            "expected visit order [A, B]");
    });

    harness.addTest("diamond visits every ancestor before the root", []() {
        auto docMgr = makeDocManager("file:///t.mt", kHierarchySource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        auto order = collectVisitOrder("D", doc->environment);
        // D extends C (-> B -> A) and L (-> A).
        int d = firstIndexOf(order, "D");
        require(d >= 0, "root D must be visited");
        require(std::count(order.begin(), order.end(), "D") == 1,
            "root D must be visited exactly once");
        for (const auto* ancestor : {"A", "B", "C", "L"}) {
            int idx = firstIndexOf(order, ancestor);
            require(idx >= 0, std::string("ancestor ") + ancestor
                + " must be visited");
            require(idx < d, std::string("ancestor ") + ancestor
                + " must be visited before root D");
        }
    });

    // MYT-756 — in a diamond on a diamond the ways up double with each level.
    harness.addTest("MYT-756 an ancestor is visited once for each of its type arguments", []() {
        std::string text = "interface Left0<T> { function get(): T; }\ninterface Right0<T> { }\n";
        for (int i = 1; i <= 12; ++i) {
            const std::string below = std::to_string(i - 1);
            const std::string parents = " extends Left" + below + "<T>, Right" + below + "<T> { }\n";
            text += "interface Left" + std::to_string(i) + "<T>" + parents;
            text += "interface Right" + std::to_string(i) + "<T>" + parents;
        }
        text += "interface Two extends Left12<Int>, Right12<String> { }\n";
        auto docMgr = makeDocManager("file:///t.mt", text);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        auto order = collectVisitOrder("Left12<Int>", doc->environment);
        require(order.size() == 25, "expected 25 visits, got " + std::to_string(order.size()));
        order = collectVisitOrder("Two", doc->environment);
        require(std::count(order.begin(), order.end(), "Left0") == 2, "expected Left0<Int> and Left0<String>");
        require(order.back() == "Two" && order.size() == 51, "got " + std::to_string(order.size()) + " visits");
    });

    harness.addTest("unknown root visits nothing", []() {
        auto docMgr = makeDocManager("file:///t.mt", kHierarchySource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        auto order = collectVisitOrder("DoesNotExist", doc->environment);
        require(order.empty(), "unknown interface should produce no visits");
    });

    harness.addTest("null registry is tolerated", []() {
        ::types::TypeSubstitutionService subst;
        int visits = 0;
        analysis::walkInterfaceHierarchy(
            "A", nullptr, subst,
            [&](const auto&, const auto&) { ++visits; });
        require(visits == 0, "null registry should produce no visits");
    });

    harness.addTest("generic parent receives concrete substitutions", []() {
        auto docMgr = makeDocManager("file:///t.mt", kHierarchySource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        // Q extends P<Impl>: when the walk reaches P, its generic parameter
        // T must be bound to Impl.
        ::types::TypeSubstitutionService subst;
        bool sawP = false;
        std::string boundT;
        analysis::walkInterfaceHierarchy(
            "Q", doc->environment->getInterfaceRegistry(), subst,
            [&](const auto& iface, const auto& substitutions) {
                if (iface.getName() == "P") {
                    sawP = true;
                    auto it = substitutions.find("T");
                    if (it != substitutions.end()) {
                        boundT = it->second;
                    }
                }
            });
        require(sawP, "walk from Q must reach parent P");
        require(boundT == "Impl",
            "expected T bound to Impl, got '" + boundT + "'");
    });

    // MYT-497 — the parent clause substitutes structurally. The engine's
    // resolveGenericType splits at the first '[' and turned `B<List<T[]>>`
    // into `B<List<>[]>>`.
    harness.addTest("MYT-497 parent clause with a nested array argument substitutes structurally", []() {
        auto docMgr = makeDocManager("file:///t.mt",
            "interface B<U> {\n"
            "    function take(U u): void;\n"
            "}\n"
            "interface A<T> extends B<List<T[]>> {\n"
            "}\n");
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");
        auto registry = doc->environment->getInterfaceRegistry();

        ::types::TypeSubstitutionService subst;
        std::string boundU;
        analysis::walkInterfaceHierarchy("A<Int>", registry, subst,
            [&](const auto& iface, const auto& substitutions) {
                if (iface.getName() != "B") return;
                auto it = substitutions.find("U");
                if (it != substitutions.end()) boundU = it->second;
            });
        require(boundU == "List<Int[]>", "expected U bound to List<Int[]>, got '" + boundU + "'");
    });
}

} // namespace mtype::lsp::test
