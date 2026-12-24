#include "AstPositionIndexTestSuite.hpp"
#include "../src/DocumentManager.hpp"
#include "../src/analysis/AstPositionIndex.hpp"
#include "../src/analysis/MemberAtCursor.hpp"
#include "../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../mType/ast/nodes/classes/MemberAccessNode.hpp"
#include "../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../mType/ast/nodes/functions/FunctionCallNode.hpp"
#include "../../mType/ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../mType/ast/nodes/expressions/VariableNode.hpp"
#include "TestFixtures.hpp"

#include <set>
#include <string>

namespace mtype::lsp::test {

namespace {

// Line numbers (0-based) are load-bearing: the position-index functions
// match the cursor against the node's parse anchor (the name token).
const char* kSource =
    "class Foo {\n"                                  // 0
    "    public function bar(): Foo {\n"             // 1
    "        return this;\n"                         // 2
    "    }\n"                                        // 3
    "}\n"                                            // 4
    "function helper(): int {\n"                     // 5
    "    return 3;\n"                                // 6
    "}\n"                                            // 7
    "function main(): void {\n"                      // 8
    "    Foo f = new Foo();\n"                       // 9
    "    f.bar();\n"                                 // 10 ('bar' at col 6)
    "    int h = helper();\n"                        // 11 ('helper' at col 12)
    "}\n"                                            // 12
    "main();\n";                                     // 13

} // namespace

void AstPositionIndexTestSuite::registerTests(LspTestHarness& harness) {

    // === walkAst ===

    harness.addTest("walkAst visits nodes of a parsed document", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr, "document should exist");

        int visited = 0;
        walkAst(doc->ast, [&](const ast::ASTNode*) {
            ++visited;
            return false;
        });
        require(visited > 5, "expected the walk to reach multiple nodes, got "
            + std::to_string(visited));
    });

    harness.addTest("walkAst stops as soon as visit returns true", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr, "document should exist");

        int visited = 0;
        bool stopped = walkAst(doc->ast, [&](const ast::ASTNode*) {
            ++visited;
            return true;
        });
        require(stopped, "walkAst should report the early stop");
        require(visited == 1, "expected exactly 1 visit, got "
            + std::to_string(visited));
    });

    // === findMethodCallAt ===

    harness.addTest("findMethodCallAt hits the call anchored at the cursor", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr, "document should exist");

        const auto* call = findMethodCallAt(doc->ast, 10, 6, "bar");
        require(call != nullptr, "expected MethodCallNode for f.bar() at 10:6");
        require(call->getMethodName() == "bar",
            "expected method name 'bar', got '" + call->getMethodName() + "'");
    });

    harness.addTest("findMethodCallAt rejects a non-matching name", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr, "document should exist");

        require(findMethodCallAt(doc->ast, 10, 6, "baz") == nullptr,
            "name mismatch should return null");
    });

    harness.addTest("findMethodCallAt rejects the wrong line", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr, "document should exist");

        require(findMethodCallAt(doc->ast, 2, 6, "bar") == nullptr,
            "wrong line should return null");
    });

    // === findFunctionCallAt ===

    harness.addTest("findFunctionCallAt hits a free function call", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr, "document should exist");

        // FunctionCallNode is anchored after its argument list (not at the
        // name token like MethodCallNode), so findFunctionCallAt matches by
        // line + name; the column argument cannot discriminate.
        const auto* call = findFunctionCallAt(doc->ast, 11, 12, "helper");
        require(call != nullptr, "expected FunctionCallNode for helper() on line 11");

        require(findFunctionCallAt(doc->ast, 5, 12, "helper") == nullptr,
            "wrong line should return null");
        require(findFunctionCallAt(doc->ast, 11, 12, "nope") == nullptr,
            "name mismatch should return null");
    });

    // === findEnclosingCallable ===

    harness.addTest("findEnclosingCallable finds the function around the cursor", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr, "document should exist");

        const auto* callable = findEnclosingCallable(doc->ast, 10, 4);
        require(callable != nullptr,
            "cursor inside main's body should have an enclosing callable");
    });

    harness.addTest("findEnclosingCallable returns null before any callable", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr, "document should exist");

        // Matching is by source-anchor line only (no body end ranges), so
        // "null" is only reachable when the cursor precedes every callable
        // anchor. Line 0 is the class declaration — bar's anchor is line 1.
        require(findEnclosingCallable(doc->ast, 0, 0) == nullptr,
            "cursor before any callable anchor should resolve to null");
    });

    harness.addTest("findEnclosingCallable after all bodies picks the nearest preceding one", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr, "document should exist");

        // BY DESIGN best-effort pin: anchors carry no end ranges, so a
        // top-level cursor after main's body (line 13, `main();`) resolves
        // to the nearest preceding callable rather than null.
        require(findEnclosingCallable(doc->ast, 13, 0) != nullptr,
            "anchor-only matching resolves trailing top-level lines to the last callable");
    });

    // === findEnclosingClass ===

    harness.addTest("findEnclosingClass finds the class around the cursor", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr, "document should exist");

        const auto* cls = findEnclosingClass(doc->ast, 2, 8);
        require(cls != nullptr, "cursor inside Foo should find the class");
        require(cls->getClassName() == "Foo",
            "expected class 'Foo', got '" + cls->getClassName() + "'");
    });

    harness.addTest("findEnclosingClass returns null in a classless document", []() {
        // Matching is by source-anchor line only, so once a class anchor
        // precedes the cursor it always wins; null is only reachable when
        // no class anchor precedes the cursor at all.
        auto docMgr = makeDocManager("file:///noclass.mt",
            "function lone(): void {\n"
            "    print(1);\n"
            "}\n"
            "lone();\n");
        auto* doc = docMgr->getDocument("file:///noclass.mt");
        require(doc != nullptr, "document should exist");

        require(findEnclosingClass(doc->ast, 1, 4) == nullptr,
            "classless document should have no enclosing class");
    });

    // MYT-496 — field reads are anchored at the member-name token, like calls.
    harness.addTest("MYT-496 findMemberAccessAt matches the member-name token", []() {
        auto docMgr = makeDocManager("file:///t.mt",
            "class Foo {\n"                                  // 0
            "    public int count;\n"                        // 1
            "}\n"                                            // 2
            "Foo f = new Foo();\n"                           // 3
            "int n = f.count;\n");                           // 4 ('count' at cols 10-14)
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->isParsed, "doc should parse");

        const auto* access = findMemberAccessAt(doc->ast, 4, 12, "count");
        require(access != nullptr && access->getMemberName() == "count",
            "cursor inside 'count' should find the MemberAccessNode");
        require(findMemberAccessAt(doc->ast, 4, 8, "count") == nullptr,
            "cursor on the receiver 'f' is not on the member name");
        require(findMemberAccessAt(doc->ast, 4, 15, "count") == nullptr,
            "cursor past the member name does not match");
        require(findMemberAccessAt(doc->ast, 4, 12, "other") == nullptr, "name must match");
    });

    // MYT-497 — writes are anchored at the operator, so the member name is
    // found in the document's tokens.
    harness.addTest("MYT-497 findMemberAssignmentAt matches the member-name token of a write", []() {
        auto docMgr = makeDocManager("file:///t.mt",
            "class Foo {\n"                                  // 0
            "    public int count;\n"                        // 1
            "}\n"                                            // 2
            "Foo f = new Foo();\n"                           // 3
            "f.count = 3;\n"                                 // 4 ('count' at cols 2-6, '=' at 8)
            "f.count += 1;\n"                                // 5 ('count' at cols 2-6)
            "Foo? g = f;\n"                                  // 6
            "g?.count = 4;\n");                              // 7 ('count' at cols 3-7)
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->isParsed, "doc should parse");
        const auto& toks = doc->tokens;

        const auto* write = analysis::findMemberAssignmentAt(doc->ast, toks, 4, 4, "count");
        require(write != nullptr && write->getMemberName() == "count", "cursor inside 'count' of f.count = 3");
        require(analysis::findMemberAssignmentAt(doc->ast, toks, 4, 0, "count") == nullptr,
            "cursor on the receiver 'f' is not on the member name");
        require(analysis::findMemberAssignmentAt(doc->ast, toks, 4, 8, "count") == nullptr,
            "cursor on '=' is not on the member name");
        require(analysis::findMemberAssignmentAt(doc->ast, toks, 4, 4, "other") == nullptr, "name must match");
        require(analysis::findMemberAssignmentAt(doc->ast, toks, 5, 6, "count") != nullptr,
            "compound f.count += 1 is a write too");
        require(analysis::findMemberAssignmentAt(doc->ast, toks, 7, 3, "count") != nullptr,
            "safe-navigation g?.count = 4 is a write too");
        require(analysis::findMemberAssignmentAt(doc->ast, {}, 4, 4, "count") == nullptr,
            "no tokens, no match (the name has no AST location)");

        auto target = analysis::memberAtCursor(doc->environment, doc->ast, toks, 5, 4, "count");
        require(target.has_value() && target->isField && !target->fromSuper && target->receiverType == "Foo",
            "memberAtCursor types the write's receiver (and isn't fooled by the compound's synthesized read)");
    });

    // The tree of `t += v` is that of `t = t + v` with one node for both t.
    harness.addTest("walkAst visits the target of a compound assignment once", []() {
        auto docMgr = makeDocManager("file:///t.mt",
            "class Foo {\n"
            "    public int count;\n"
            "    public int[] cells;\n"
            "}\n"
            "function f(): Foo { return new Foo(); }\n"
            "function i(): int { return 0; }\n"
            "f().count += i();\n"
            "f().cells[i()] -= 1;\n"
            "f().cells[i()] = i();\n");
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->isParsed, "doc should parse");

        std::set<const ast::ASTNode*> nodes;
        int visits = 0;
        int calls = 0;
        walkAst(doc->ast, [&](const ast::ASTNode* n) {
            nodes.insert(n);
            ++visits;
            if (dynamic_cast<const ast::nodes::functions::FunctionCallNode*>(n)) ++calls;
            return false;
        });
        require(visits == static_cast<int>(nodes.size()), "no node is visited twice");
        require(calls == 7, "seven calls are written, got " + std::to_string(calls));
    });

    harness.addTest("MYT-497 findSuperFieldAt matches super.f reads and writes", []() {
        auto docMgr = makeDocManager("file:///t.mt",
            "class Box<T> {\n"                               // 0
            "    protected T value;\n"                       // 1
            "    protected int count;\n"                     // 2
            "}\n"                                            // 3
            "class IntBox extends Box<Int> {\n"              // 4
            "    public function a(): Int {\n"               // 5
            "        return super.value;\n"                  // 6 ('super' 15-19, 'value' 21-25)
            "    }\n"                                        // 7
            "    public function b(): void {\n"              // 8
            "        super.value = null;\n"                  // 9 ('value' 14-18)
            "        super.count += 1;\n"                    // 10 ('count' 14-18)
            "    }\n"                                        // 11
            "}\n");                                          // 12
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->isParsed, "doc should parse");
        const auto& toks = doc->tokens;

        require(analysis::findSuperFieldAt(doc->ast, toks, 6, 23, "value"), "super.value read");
        require(!analysis::findSuperFieldAt(doc->ast, toks, 6, 17, "value"), "cursor on 'super' is not the name");
        require(!analysis::findSuperFieldAt(doc->ast, toks, 6, 23, "count"), "name must match");
        require(analysis::findSuperFieldAt(doc->ast, toks, 9, 16, "value"), "super.value = null write");
        require(analysis::findSuperFieldAt(doc->ast, toks, 10, 16, "count"), "super.count += 1 write");

        auto target = analysis::memberAtCursor(doc->environment, doc->ast, toks, 6, 23, "value");
        require(target.has_value() && target->isField && target->fromSuper && target->receiverType == "Box<Int>",
            "super.value targets the extends clause with its arguments, got '"
                + (target ? target->receiverType : std::string("none")) + "'");
    });

    // === findPathTo / forEachChild (MYT-427) ===

    harness.addTest("MYT-427 findPathTo returns the chain from the program to the match", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->isParsed, "doc should parse");

        auto path = findPathTo(doc->ast, [](const ast::ASTNode* n) {
            auto* call = dynamic_cast<const ast::nodes::classes::MethodCallNode*>(n);
            return call && call->getMethodName() == "bar";
        });
        require(path.size() >= 3, "expected program -> ... -> call, got " + std::to_string(path.size()));
        require(dynamic_cast<const ast::nodes::statements::ProgramNode*>(path.front()) != nullptr,
            "the chain should start at the program");
        require(dynamic_cast<const ast::nodes::classes::MethodCallNode*>(path.back()) != nullptr,
            "the chain should end at the matching call");
        for (std::size_t i = 0; i + 1 < path.size(); ++i) {
            const auto* next = path[i + 1];
            require(forEachChild(path[i], [next](const ast::ASTNode* c) { return c == next; }),
                "link " + std::to_string(i) + " is not a parent/child pair");
        }
    });

    harness.addTest("MYT-427 findPathTo returns an empty chain when nothing matches", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr, "document should exist");
        require(findPathTo(doc->ast, [](const ast::ASTNode*) { return false; }).empty(),
            "no match means no chain");
    });

    harness.addTest("MYT-427 walkAst enters a constructor's super initializer", []() {
        auto docMgr = makeDocManager("file:///super_init.mt",
            "class Base {\n    public constructor(int n) {}\n}\n"
            "class Dog extends Base {\n    public constructor(int size) : super(size) {}\n}\n");
        auto* doc = docMgr->getDocument("file:///super_init.mt");
        require(doc != nullptr && doc->isParsed, "doc should parse");
        const bool found = walkAst(doc->ast, [](const ast::ASTNode* n) {
            auto* v = dynamic_cast<const ast::nodes::expressions::VariableNode*>(n);
            return v && v->getName() == "size";
        });
        require(found, "the walk should reach `size` inside `: super(size)`");
    });
}

} // namespace mtype::lsp::test
