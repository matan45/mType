#include "ReceiverTypeResolverTestSuite.hpp"
#include "../src/DocumentManager.hpp"
#include "../src/analysis/ReceiverTypeResolver.hpp"
#include "../src/analysis/AstPositionIndex.hpp"
#include "../src/analysis/MemberHits.hpp"
#include "../src/analysis/TypeNames.hpp"
#include "../../mType/ast/nodes/classes/MemberAccessNode.hpp"
#include "../../mType/ast/nodes/expressions/VariableNode.hpp"
#include "../../mType/ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../mType/ast/nodes/classes/NewNode.hpp"
#include "../../mType/ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../mType/ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../mType/ast/nodes/expressions/CastExpression.hpp"
#include "../../mType/ast/nodes/expressions/AwaitExpression.hpp"
#include "../../mType/ast/nodes/functions/FunctionCallNode.hpp"
#include "TestFixtures.hpp"

namespace mtype::lsp::test {

namespace {

// Shared source: a class with a fluent method, a free function with a
// parameter, locals of class/array type, and a ternary receiver. Line
// numbers (0-based) are load-bearing for the cursor-positioned resolvers.
const char* kSource =
    "class Foo {\n"                                  // 0
    "    public function bar(): Foo {\n"             // 1
    "        return this;\n"                         // 2
    "    }\n"                                        // 3
    "}\n"                                            // 4
    "function takesFoo(Foo p): void {\n"             // 5
    "    p.bar();\n"                                 // 6
    "}\n"                                            // 7
    "function main(): void {\n"                      // 8
    "    Foo f = new Foo();\n"                       // 9
    "    Foo g = new Foo();\n"                       // 10
    "    int[] xs = new int[3];\n"                   // 11
    "    bool flag = true;\n"                        // 12
    "    f.bar();\n"                                 // 13
    "    (flag ? f : g).bar();\n"                    // 14
    "}\n"                                            // 15
    "main();\n";                                     // 16

// Finds the first AST node dynamic_castable to T, searching the whole
// document. Good enough here because each fixture uses each node shape once
// (or the first occurrence is the one under test).
template <typename T>
const T* findFirst(const std::vector<std::unique_ptr<ast::ASTNode>>& roots) {
    const T* result = nullptr;
    walkAst(roots, [&](const ast::ASTNode* n) {
        if (auto* typed = dynamic_cast<const T*>(n)) {
            result = typed;
            return true;
        }
        return false;
    });
    return result;
}

// MYT-497 — `name`'s type as lookupVariableType sees it from the 0-based
// cursor; "" when unresolved.
std::string bareTypeAt(const std::string& src, int line, int col, const std::string& name) {
    auto docMgr = makeDocManager("file:///t.mt", src);
    auto* doc = docMgr->getDocument("file:///t.mt");
    require(doc != nullptr && doc->environment != nullptr, "doc/env missing");
    ReceiverTypeResolver resolver(doc->environment, &doc->ast, line, col);
    return analysis::typeNameOf(resolver.lookupVariableType(name));
}

// Classes for the MYT-497 bare-field tests. Fields say `protected`: the
// parser's default is PRIVATE, which a subclass can't read.
const char* kBareFieldPrelude =
    "class Engine {\n"                                       // 0
    "    public function start(int power): void {}\n"        // 1
    "}\n"                                                    // 2
    "class Motor {\n"                                        // 3
    "    public function start(int power): void {}\n"        // 4
    "}\n"                                                    // 5
    "class Holder<T> {\n"                                    // 6
    "    protected T engine;\n"                              // 7
    "    protected static Engine spare;\n"                   // 8
    "    private Engine secret;\n"                           // 9
    "}\n";                                                   // 10

} // namespace

void ReceiverTypeResolverTestSuite::registerTests(LspTestHarness& harness) {

    // === analysis::unifiedTypeFromTypeName (pure helper; MYT-496 replaced
    // unifiedTypeFromClassName, which cut generic arguments) ===

    harness.addTest("unifiedTypeFromTypeName builds class type", []() {
        auto t = analysis::unifiedTypeFromTypeName("Foo");
        require(t != nullptr, "expected non-null type for 'Foo'");
        require(t->isClass(), "'Foo' should resolve to a class type");
        require(t->toString().find("Foo") != std::string::npos,
            "type string should mention Foo, got '" + t->toString() + "'");
    });

    harness.addTest("unifiedTypeFromTypeName builds array type for [] suffix", []() {
        auto t = analysis::unifiedTypeFromTypeName("Foo[]");
        require(t != nullptr, "expected non-null type for 'Foo[]'");
        require(t->isArray(), "'Foo[]' should resolve to an array type");
    });

    harness.addTest("unifiedTypeFromTypeName returns null for empty input", []() {
        auto t = analysis::unifiedTypeFromTypeName("");
        require(t == nullptr, "expected nullptr for empty class name");
    });

    // === lookupVariableType (string-keyed fallback chain) ===

    harness.addTest("lookupVariableType resolves class-typed local", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 13, 4);
        auto t = resolver.lookupVariableType("f");
        require(t != nullptr, "expected a type for local 'f'");
        require(t->toString().find("Foo") != std::string::npos,
            "expected Foo, got '" + t->toString() + "'");
    });

    harness.addTest("lookupVariableType resolves array-typed local", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 13, 4);
        auto t = resolver.lookupVariableType("xs");
        require(t != nullptr, "expected a type for local 'xs'");
        require(t->isArray(), "expected array type for 'xs', got '"
            + t->toString() + "'");
    });

    harness.addTest("lookupVariableType resolves parameter inside its function", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        // Cursor inside takesFoo's body (line 6).
        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 6, 4);
        auto t = resolver.lookupVariableType("p");
        require(t != nullptr, "expected a type for parameter 'p'");
        require(t->toString().find("Foo") != std::string::npos,
            "expected Foo, got '" + t->toString() + "'");
    });

    harness.addTest("lookupVariableType returns null for unknown name", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 13, 4);
        auto t = resolver.lookupVariableType("doesNotExist");
        require(t == nullptr, "expected nullptr for unknown variable");
    });

    // === resolve() over receiver AST shapes ===

    harness.addTest("resolve NewNode yields the constructed class", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        const auto* newNode =
            findFirst<ast::nodes::classes::NewNode>(doc->ast);
        require(newNode != nullptr, "expected a NewNode in the AST");

        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 9, 4);
        require(resolver.resolveName(newNode) == "Foo",
            "new Foo() should resolve to 'Foo'");
    });

    harness.addTest("resolve VariableNode yields its declared type", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        // First VariableNode named "f" anywhere in the document.
        const ast::nodes::expressions::VariableNode* var = nullptr;
        walkAst(doc->ast, [&](const ast::ASTNode* n) {
            if (auto* v = dynamic_cast<const ast::nodes::expressions::VariableNode*>(n)) {
                if (v->getName() == "f") { var = v; return true; }
            }
            return false;
        });
        require(var != nullptr, "expected a VariableNode named 'f'");

        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 13, 4);
        require(resolver.resolveName(var) == "Foo",
            "variable 'f' should resolve to 'Foo'");
    });

    harness.addTest("resolve MethodCallNode yields the method return type", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        // f.bar() at line 13, 'bar' anchored at column 6.
        const auto* call = findMethodCallAt(doc->ast, 13, 6, "bar");
        require(call != nullptr, "expected f.bar() MethodCallNode at 13:6");

        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 13, 6);
        require(resolver.resolveName(call) == "Foo",
            "f.bar() should resolve to return type 'Foo'");
    });

    harness.addTest("resolve ternary receiver yields the branch type", []() {
        auto docMgr = makeDocManager("file:///t.mt", kSource);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        const auto* ternary =
            findFirst<ast::nodes::expressions::TernaryExpNode>(doc->ast);
        require(ternary != nullptr, "expected a TernaryExpNode in the AST");

        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 14, 4);
        require(resolver.resolveName(ternary) == "Foo",
            "(flag ? f : g) should resolve to 'Foo'");
    });

    harness.addTest("resolveName returns empty for unresolvable receiver", []() {
        // A document whose only variable has no resolvable declaration from
        // the resolver's viewpoint: reference to an undeclared name still
        // parses best-effort in the LSP path.
        auto docMgr = makeDocManager("file:///t.mt",
            "function main(): void {\n"
            "    mystery.bar();\n"
            "}\n"
            "main();\n");
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        const ast::nodes::expressions::VariableNode* var = nullptr;
        walkAst(doc->ast, [&](const ast::ASTNode* n) {
            if (auto* v = dynamic_cast<const ast::nodes::expressions::VariableNode*>(n)) {
                if (v->getName() == "mystery") { var = v; return true; }
            }
            return false;
        });
        if (var == nullptr) {
            // Parser may not produce a VariableNode for the unresolved
            // receiver shape — nothing to assert against in that case.
            return;
        }

        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 1, 4);
        require(resolver.resolveName(var).empty(),
            "undeclared receiver should resolve to empty name");
    });

    // === MYT-425: members resolved through TypeHierarchy ===

    harness.addTest("MYT-425 super resolves a generic parent to its base name", []() {
        const char* src =
            "class Box<T> {\n"                                  // 0
            "    public function get(): T { return null; }\n"   // 1
            "}\n"                                               // 2
            "class IntBox extends Box<Int> {\n"                 // 3
            "    public function probe(): void {\n"             // 4
            "        super.get();\n"                            // 5
            "    }\n"                                           // 6
            "}\n";                                              // 7
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 5, 14);
        auto type = resolver.lookupVariableType("super");
        require(type != nullptr && type->getName() == "Box",
            "super inside IntBox extends Box<Int> should be Box, not the raw 'Box<Int>'");
        // MYT-496 — the arguments are kept on the type, so Box's members
        // substitute T when reached through `super`.
        require(type->toString() == "Box<Int>",
            "super should keep the extends clause's arguments, got '" + type->toString() + "'");
    });

    harness.addTest("MYT-425 super without extends is the implicit Object", []() {
        const char* src =
            "class Plain {\n"                                   // 0
            "    public function probe(): void {\n"             // 1
            "        super.toString();\n"                       // 2
            "    }\n"                                           // 3
            "}\n";                                              // 4
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 2, 14);
        auto type = resolver.lookupVariableType("super");
        require(type != nullptr && type->getName() == "Object", "super of a root class should be Object");
    });

    harness.addTest("MYT-425 inherited generic return is substituted", []() {
        const char* src =
            "class Apple {\n"                                   // 0
            "    public function crunch(): void {}\n"           // 1
            "}\n"                                               // 2
            "class Box<T> {\n"                                  // 3
            "    public function get(): T { return null; }\n"   // 4
            "}\n"                                               // 5
            "class AppleBox extends Box<Apple> {\n"             // 6
            "}\n"                                               // 7
            "AppleBox ab = new AppleBox();\n"                   // 8
            "ab.get().crunch();\n";                             // 9
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        const auto* crunch = findMethodCallAt(doc->ast, 9, 9, "crunch");
        require(crunch != nullptr, "expected ab.get().crunch() MethodCallNode at 9:9");
        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 9, 9);
        require(resolver.resolveName(crunch->getObject()) == "Apple",
            "ab.get() should return Apple (T bound by extends Box<Apple>)");
    });

    harness.addTest("MYT-425 inherited field types a chained receiver", []() {
        const char* src =
            "class Engine {\n"                                  // 0
            "    public function start(): void {}\n"            // 1
            "}\n"                                               // 2
            "class Vehicle {\n"                                 // 3
            "    public Engine engine;\n"                       // 4
            "}\n"                                               // 5
            "class Car extends Vehicle {\n"                     // 6
            "}\n"                                               // 7
            "Car c = new Car();\n"                              // 8
            "c.engine.start();\n";                              // 9
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        const auto* start = findMethodCallAt(doc->ast, 9, 9, "start");
        require(start != nullptr, "expected c.engine.start() MethodCallNode at 9:9");
        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 9, 9);
        require(resolver.resolveName(start->getObject()) == "Engine",
            "c.engine should resolve through the inherited Vehicle.engine field");
    });

    harness.addTest("MYT-425 interface method return is substituted along extends", []() {
        const char* src =
            "class Apple {\n"                                           // 0
            "    public function crunch(): void {}\n"                   // 1
            "}\n"                                                       // 2
            "interface Supplier<T> {\n"                                 // 3
            "    function get(): T;\n"                                  // 4
            "}\n"                                                       // 5
            "interface AppleSupplier extends Supplier<Apple> {\n"       // 6
            "    function extra(): void;\n"                             // 7
            "}\n"                                                       // 8
            "class Orchard implements AppleSupplier {\n"                // 9
            "    public function get(): Apple { return new Apple(); }\n" // 10
            "    public function extra(): void {}\n"                    // 11
            "}\n"                                                       // 12
            "AppleSupplier s = new Orchard();\n"                        // 13
            "s.get().crunch();\n";                                      // 14
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        const auto* crunch = findMethodCallAt(doc->ast, 14, 8, "crunch");
        require(crunch != nullptr, "expected s.get().crunch() MethodCallNode at 14:8");
        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 14, 8);
        require(resolver.resolveName(crunch->getObject()) == "Apple",
            "s.get() should return Apple (T bound by AppleSupplier extends Supplier<Apple>)");
    });

    // === MYT-496: receivers and members keep their generic arguments ===

    harness.addTest("MYT-496 unifiedTypeFromTypeName keeps generic args", []() {
        auto t = analysis::unifiedTypeFromTypeName("Box<Int>");
        require(t != nullptr && t->isClass(), "expected a class type for 'Box<Int>'");
        require(t->getName() == "Box", "getName() must stay the base name, got '" + t->getName() + "'");
        require(t->getTypeArguments().size() == 1 && t->getTypeArguments()[0]->getName() == "Int",
            "expected one type argument Int");
        require(t->toString() == "Box<Int>", "round trip failed: '" + t->toString() + "'");
    });

    harness.addTest("MYT-496 unifiedTypeFromTypeName parses nested generics, arrays and nullable", []() {
        auto nested = analysis::unifiedTypeFromTypeName("Map<String, List<Int[]>>");
        require(nested != nullptr && nested->getTypeArguments().size() == 2, "Map should have two arguments");
        const auto& list = nested->getTypeArguments()[1];
        require(list->getName() == "List" && list->getTypeArguments().size() == 1
                && list->getTypeArguments()[0]->isArray(),
            "second argument should be List<Int[]>");
        require(nested->toString() == "Map<String, List<Int[]>>", "got '" + nested->toString() + "'");

        auto arrayOfGeneric = analysis::unifiedTypeFromTypeName("Box<Int>[]");
        require(arrayOfGeneric != nullptr && arrayOfGeneric->isArray()
                && arrayOfGeneric->getElementType()->toString() == "Box<Int>",
            "'Box<Int>[]' should be an array of Box<Int>");

        auto nullable = analysis::unifiedTypeFromTypeName("Foo?");
        require(nullable != nullptr && nullable->isNullable() && nullable->getName() == "Foo",
            "'Foo?' should be a nullable Foo");
        auto nullableArray = analysis::unifiedTypeFromTypeName("Foo[]?");
        require(nullableArray != nullptr && nullableArray->isArray() && nullableArray->isNullable(),
            "'Foo[]?' should be a nullable array");

        require(analysis::unifiedTypeFromTypeName("Box<Int") == nullptr, "unbalanced '<' must not parse");
        require(analysis::unifiedTypeFromTypeName("Map<K,V>>") == nullptr, "stray '>' must not parse");
    });

    harness.addTest("MYT-496 substituteTypeName handles nested arrays and spacing", []() {
        using analysis::substituteTypeName;
        require(substituteTypeName("List<T[]>", {{"T", "Int"}}) == "List<Int[]>",
            "List<T[]> should become List<Int[]> (the engine's resolveGenericType gives List<>[]>)");
        require(substituteTypeName("Map<K,V>", {{"K", "String"}, {"V", "Int"}}) == "Map<String, Int>",
            "arguments print with ', '");
        require(substituteTypeName("T?", {{"T", "Foo"}}) == "Foo?", "nullable kept");
        require(substituteTypeName("T[][]", {{"T", "int"}}) == "int[][]", "array dimensions kept");
        require(substituteTypeName("Box<List<T>>", {{"T", "Map<String, Int>"}}) == "Box<List<Map<String, Int>>>",
            "a generic replacement nests");
        require(substituteTypeName("List<T>", {}) == "List<T>", "empty bindings are the identity");
    });

    harness.addTest("MYT-496 local Box<Int> keeps its type argument", []() {
        const char* src =
            "class Box<T> {\n"                                  // 0
            "    public function get(): T { return null; }\n"   // 1
            "}\n"                                               // 2
            "Box<Int> b = new Box<Int>();\n"                    // 3
            "b.get();\n";                                       // 4
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 4, 0);
        auto type = resolver.lookupVariableType("b");
        require(type != nullptr && type->toString() == "Box<Int>",
            "expected Box<Int>, got '" + (type ? type->toString() : std::string("null")) + "'");
        require(type->getName() == "Box", "getName() stays the base name");
    });

    harness.addTest("MYT-599 new Box<Int[]>(a) keeps its array type argument", []() {
        // The generic-argument parser behind `new` used to drop `[` and `]`,
        // so this NewNode was named Box<Int> and resolved without the array.
        const char* src =
            "class Box<T> {\n"                                  // 0
            "    public constructor(T v) {}\n"                  // 1
            "}\n"                                               // 2
            "Int[] a = new Int[2];\n"                           // 3
            "Box<Int[]> b = new Box<Int[]>(a);\n";              // 4
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        const auto* newNode = findFirst<ast::nodes::classes::NewNode>(doc->ast);
        require(newNode != nullptr, "expected a NewNode in the AST");

        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 4, 0);
        const std::string name = resolver.resolveTypeName(newNode);
        require(name == "Box<Int[]>", "expected Box<Int[]>, got '" + name + "'");
    });

    harness.addTest("MYT-600 call-site type argument keeps its array suffix", []() {
        // `id<Int[]>(a)` was parsed as comparisons before MYT-600: the call-site
        // type-argument parser accepted only names and nested `<...>`.
        const char* src =
            "function <T> id(T x): T {\n"                       // 0
            "    return x;\n"                                   // 1
            "}\n"                                               // 2
            "Int[] a = new Int[2];\n"                           // 3
            "Int[] b = id<Int[]>(a);\n";                        // 4
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr, "doc missing");

        const auto* call = findFirst<ast::nodes::functions::FunctionCallNode>(doc->ast);
        require(call != nullptr, "expected a FunctionCallNode in the AST");
        const auto& typeArgs = call->getGenericTypeArguments();
        require(typeArgs.size() == 1 && typeArgs[0] == "Int[]",
            "expected type argument Int[], got " + std::to_string(typeArgs.size()) + " argument(s)" +
            (typeArgs.empty() ? std::string() : " starting with '" + typeArgs[0] + "'"));
    });

    harness.addTest("MYT-496 b.get() substitutes T from the receiver's declared type", []() {
        const char* src =
            "class Apple {\n"                                   // 0
            "    public function crunch(): void {}\n"           // 1
            "}\n"                                               // 2
            "class Box<T> {\n"                                  // 3
            "    public function get(): T { return null; }\n"   // 4
            "}\n"                                               // 5
            "Box<Apple> b = new Box<Apple>();\n"                // 6
            "b.get().crunch();\n";                              // 7
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        const auto* crunch = findMethodCallAt(doc->ast, 7, 8, "crunch");
        require(crunch != nullptr, "expected b.get().crunch() MethodCallNode at 7:8");
        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 7, 8);
        require(resolver.resolveName(crunch->getObject()) == "Apple",
            "b.get() should return Apple (T bound by the receiver's own Box<Apple>)");
    });

    harness.addTest("MYT-496 parameter keeps generic args and array shape", []() {
        const char* src =
            "class Apple {\n"                                           // 0
            "    public function crunch(): void {}\n"                   // 1
            "}\n"                                                       // 2
            "class Box<T> {\n"                                          // 3
            "    public function get(): T { return null; }\n"           // 4
            "}\n"                                                       // 5
            "function use(Box<Apple> box, Apple[] apples): void {\n"    // 6
            "    box.get().crunch();\n"                                 // 7
            "    apples[0].crunch();\n"                                 // 8
            "}\n";                                                      // 9
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 7, 4);
        auto box = resolver.lookupVariableType("box");
        require(box != nullptr && box->toString() == "Box<Apple>",
            "parameter box should be Box<Apple>, got '" + (box ? box->toString() : std::string("null")) + "'");
        auto apples = resolver.lookupVariableType("apples");
        require(apples != nullptr && apples->isArray() && apples->toString() == "Apple[]",
            "parameter apples should be Apple[] (not the old classType(\"Array\"))");

        const auto* viaBox = findMethodCallAt(doc->ast, 7, 14, "crunch");
        require(viaBox != nullptr, "expected box.get().crunch() at 7:14");
        require(resolver.resolveName(viaBox->getObject()) == "Apple", "box.get() should return Apple");
        const auto* viaIndex = findMethodCallAt(doc->ast, 8, 14, "crunch");
        require(viaIndex != nullptr, "expected apples[0].crunch() at 8:14");
        ReceiverTypeResolver atIndex(doc->environment, &doc->ast, 8, 14);
        require(atIndex.resolveName(viaIndex->getObject()) == "Apple", "apples[0] should be an Apple");
    });

    harness.addTest("MYT-496 constructor parameter types resolve", []() {
        const char* src =
            "class Apple {\n"                                   // 0
            "    public function crunch(): void {}\n"           // 1
            "}\n"                                               // 2
            "class Holder {\n"                                  // 3
            "    public constructor(Apple a) {\n"               // 4
            "        a.crunch();\n"                             // 5
            "    }\n"                                           // 6
            "}\n";                                              // 7
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 5, 8);
        auto type = resolver.lookupVariableType("a");
        require(type != nullptr && type->getName() == "Apple",
            "constructor parameter a should be Apple, got '" + (type ? type->toString() : std::string("null")) + "'");
    });

    harness.addTest("MYT-496 member typed Bag<T> substitutes through a chain", []() {
        const char* src =
            "class Apple {\n"                                   // 0
            "    public function crunch(): void {}\n"           // 1
            "}\n"                                               // 2
            "class Bag<T> {\n"                                  // 3
            "    public function first(): T { return null; }\n" // 4
            "}\n"                                               // 5
            "class Crate<T> {\n"                                // 6
            "    public Bag<T> items;\n"                        // 7
            "}\n"                                               // 8
            "Crate<Apple> c = new Crate<Apple>();\n"            // 9
            "c.items.first().crunch();\n";                      // 10
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 10, 16);
        const auto* first = findMethodCallAt(doc->ast, 10, 8, "first");
        require(first != nullptr, "expected c.items.first() at 10:8");
        require(resolver.resolveTypeName(first->getObject()) == "Bag<Apple>",
            "c.items should be Bag<Apple> (field typed Bag<T>, T bound by Crate<Apple>), got '"
                + resolver.resolveTypeName(first->getObject()) + "'");
        const auto* crunch = findMethodCallAt(doc->ast, 10, 16, "crunch");
        require(crunch != nullptr, "expected ....crunch() at 10:16");
        require(resolver.resolveName(crunch->getObject()) == "Apple", "c.items.first() should return Apple");
    });

    harness.addTest("MYT-496 index access on a non-array receiver stays unresolved", []() {
        const char* src =
            "class Apple {\n"                                   // 0
            "    public function crunch(): void {}\n"           // 1
            "}\n"                                               // 2
            "class Bag<T> {\n"                                  // 3
            "    public function first(): T { return null; }\n" // 4
            "}\n"                                               // 5
            "Bag<Apple> bag = new Bag<Apple>();\n"              // 6
            "bag[0].crunch();\n";                               // 7
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        const auto* crunch = findMethodCallAt(doc->ast, 7, 7, "crunch");
        if (crunch == nullptr) return;  // parser recovery may drop the shape
        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 7, 7);
        require(resolver.resolveName(crunch->getObject()).empty(),
            "indexing a non-array must not guess the first type argument (Apple)");
    });

    harness.addTest("MYT-496 field access on an array receiver types length", []() {
        const char* src =
            "class Foo {}\n"                                    // 0
            "Foo[] fs = new Foo[2];\n"                          // 1
            "int n = fs.length;\n";                             // 2
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");

        const auto* access = findMemberAccessAt(doc->ast, 2, 11, "length");
        require(access != nullptr, "expected fs.length MemberAccessNode at 2:11");
        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 2, 11);
        require(resolver.resolveTypeName(access->getObject()) == "Foo[]", "fs should keep its array shape");
        require(resolver.resolveTypeName(access) == "int", "fs.length should be int");
    });

    // === MYT-497: bare field receivers inside methods ===

    // === MYT-533: a type-parameter receiver erases to its bound for member lookups ===

    harness.addTest("MYT-533 a T field's member-lookup type is its bound; its declared type stays T", []() {
        const std::string src =
            "class Fruit {\n"                                  // 0
            "    public function crunch(int bites): void {}\n" // 1
            "}\n"                                              // 2
            "class Bag<T extends Fruit> {\n"                   // 3
            "    public T item;\n"                             // 4
            "    public function m(): void {\n"                // 5
            "        item.crunch(2);\n"                        // 6
            "    }\n"                                          // 7
            "}\n";                                             // 8
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");
        const auto* crunch = findMethodCallAt(doc->ast, 6, 13, "crunch");
        require(crunch != nullptr, "expected item.crunch(2)");
        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 6, 13);
        require(resolver.resolveTypeName(crunch->getObject()) == "Fruit",
            "item erases to T's bound Fruit, got '" + resolver.resolveTypeName(crunch->getObject()) + "'");
        require(resolver.resolveName(crunch->getObject()) == "Fruit", "resolveName erases too");
        require(analysis::typeNameOf(resolver.lookupVariableType("item")) == "T",
            "the declared type stays T for display");
        require(analysis::typeNameOf(resolver.eraseTypeParameter(analysis::unifiedTypeFromTypeName("T?")))
                    == "Fruit?",
            "T? erases to Fruit? (nullability kept)");
        require(analysis::typeNameOf(resolver.eraseTypeParameter(analysis::unifiedTypeFromTypeName("Bag<T>")))
                    == "Bag<T>",
            "only a bare top-level type parameter erases");
    });

    harness.addTest("MYT-533 an unbounded T erases to Object; an undeclared name is left alone", []() {
        const std::string src =
            "class Box<T> {\n"                                  // 0
            "    public T v;\n"                                 // 1
            "    public function m(): void {\n"                 // 2
            "        v.toString();\n"                           // 3
            "    }\n"                                           // 4
            "}\n"                                               // 5
            "int z = 1;\n";                                     // 6
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");
        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 3, 9);
        require(analysis::typeNameOf(resolver.eraseTypeParameter(resolver.lookupVariableType("v"))) == "Object",
            "an unbounded T erases to Object");
        require(analysis::typeNameOf(resolver.eraseTypeParameter(analysis::unifiedTypeFromTypeName("U"))) == "U",
            "U is not declared here");
        ReceiverTypeResolver outside(doc->environment, &doc->ast, 6, 0);
        require(analysis::typeNameOf(outside.eraseTypeParameter(analysis::unifiedTypeFromTypeName("T"))) == "T",
            "below the class its T is not in scope");
    });

    harness.addTest("MYT-740 a T with several bounds erases to the one that has the member", []() {
        const std::string src =
            "interface Named { function name(): string; }\n"          // 0
            "interface Sized { function size(): int; }\n"             // 1
            "class Bag<U extends Sized, T extends Named, T extends U> {\n" // 2
            "    public T item;\n"                                    // 3
            "    public function m(): void {\n"                       // 4
            "        item.size();\n"                                  // 5
            "    }\n"                                                 // 6
            "}\n";                                                    // 7
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");
        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 5, 13);
        const auto item = resolver.lookupVariableType("item");
        require(analysis::typeNameOf(resolver.eraseTypeParameter(item, "size")) == "Sized", "size() is Sized's");
        require(analysis::typeNameOf(resolver.eraseTypeParameter(item, "name")) == "Named", "name() is Named's");
        require(analysis::typeNameOf(resolver.eraseTypeParameter(item, "nope")) == "Named",
            "the first bound when none has the member");
        require(resolver.memberTypeNames(item) == std::vector<std::string>{"Named", "Sized"},
            "every bound, the chain through U followed");
    });

    harness.addTest("MYT-497 bare inherited field from a generic parent substitutes", []() {
        const std::string src = std::string(kBareFieldPrelude) +
            "class Car extends Holder<Engine> {\n"                  // 11
            "    public function go(): void {\n"                    // 12
            "        engine.start(1);\n"                            // 13
            "    }\n"                                               // 14
            "}\n";                                                  // 15
        const std::string type = bareTypeAt(src, 13, 9, "engine");
        require(type == "Engine", "engine should be Holder<Engine>'s T engine, got '" + type + "'");
    });

    harness.addTest("MYT-497 bare own private field resolves", []() {
        const std::string src = std::string(kBareFieldPrelude) +
            "class Car {\n"                                         // 11
            "    Engine engine;\n"                                  // 12
            "    public function go(): void {\n"                    // 13
            "        engine.start(1);\n"                            // 14
            "    }\n"                                               // 15
            "}\n";                                                  // 16
        require(bareTypeAt(src, 14, 9, "engine") == "Engine", "a class reads its own private field");
    });

    harness.addTest("MYT-497 bare private field of a parent does not resolve", []() {
        const std::string src = std::string(kBareFieldPrelude) +
            "class Car extends Holder<Engine> {\n"                  // 11
            "    public function go(): void {\n"                    // 12
            "        secret.start(1);\n"                            // 13
            "    }\n"                                               // 14
            "}\n";                                                  // 15
        const std::string type = bareTypeAt(src, 13, 9, "secret");
        require(type.empty(), "Holder's private secret is not reachable from Car, got '" + type + "'");
    });

    harness.addTest("MYT-497 a local of the same name shadows the bare field", []() {
        const std::string src = std::string(kBareFieldPrelude) +
            "class Car extends Holder<Engine> {\n"                  // 11
            "    public function go(): void {\n"                    // 12
            "        Motor engine = new Motor();\n"                 // 13
            "        engine.start(1);\n"                            // 14
            "    }\n"                                               // 15
            "}\n";                                                  // 16
        require(bareTypeAt(src, 14, 9, "engine") == "Motor", "the local Motor engine wins over the field");
    });

    harness.addTest("MYT-497 a parameter of the same name shadows the bare field", []() {
        const std::string src = std::string(kBareFieldPrelude) +
            "class Car extends Holder<Engine> {\n"                  // 11
            "    public function go(Motor engine): void {\n"        // 12
            "        engine.start(1);\n"                            // 13
            "    }\n"                                               // 14
            "}\n";                                                  // 15
        require(bareTypeAt(src, 13, 9, "engine") == "Motor", "the parameter Motor engine wins over the field");
    });

    harness.addTest("MYT-497 static method sees inherited statics, not instance fields", []() {
        const std::string src = std::string(kBareFieldPrelude) +
            "class Car extends Holder<Engine> {\n"                  // 11
            "    public static function make(): void {\n"           // 12
            "        engine.start(1);\n"                            // 13
            "        spare.start(2);\n"                             // 14
            "    }\n"                                               // 15
            "}\n";                                                  // 16
        const std::string instanceType = bareTypeAt(src, 13, 9, "engine");
        require(instanceType.empty(), "no `this` in a static method, got '" + instanceType + "'");
        require(bareTypeAt(src, 14, 9, "spare") == "Engine", "Holder's static spare is reachable from Car::make");
    });

    harness.addTest("MYT-497 bare field in a constructor resolves", []() {
        const std::string src = std::string(kBareFieldPrelude) +
            "class Car extends Holder<Engine> {\n"                  // 11
            "    public constructor() {\n"                          // 12
            "        engine.start(1);\n"                            // 13
            "    }\n"                                               // 14
            "}\n";                                                  // 15
        require(bareTypeAt(src, 13, 9, "engine") == "Engine", "constructors are instance contexts");
    });

    harness.addTest("MYT-497 a free function below the class does not see its fields", []() {
        const std::string src = std::string(kBareFieldPrelude) +
            "class Car extends Holder<Engine> {\n"                  // 11
            "    public function go(): void {}\n"                   // 12
            "}\n"                                                   // 13
            "function drive(): void {\n"                            // 14
            "    engine.start(1);\n"                                // 15
            "}\n";                                                  // 16
        const std::string type = bareTypeAt(src, 15, 5, "engine");
        require(type.empty(), "drive() is not a member of Car, got '" + type + "'");
    });

    harness.addTest("MYT-497 script code below the class does not see its fields", []() {
        const std::string src = std::string(kBareFieldPrelude) +
            "class Car extends Holder<Engine> {\n"                  // 11
            "    public function go(): void {}\n"                   // 12
            "}\n"                                                   // 13
            "Car c = new Car();\n"                                  // 14
            "engine.start(1);\n";                                   // 15
        const std::string type = bareTypeAt(src, 15, 1, "engine");
        require(type.empty(), "top-level code after Car is outside its methods, got '" + type + "'");
    });

    harness.addTest("MYT-497 bareFieldHit names the declaring class and honours shadowing", []() {
        const std::string src = std::string(kBareFieldPrelude) +
            "class Car extends Holder<Engine> {\n"                  // 11
            "    public function go(): void {\n"                    // 12
            "        engine.start(1);\n"                            // 13
            "    }\n"                                               // 14
            "    public function other(Motor engine): void {\n"     // 15
            "        engine.start(2);\n"                            // 16
            "    }\n"                                               // 17
            "}\n";                                                  // 18
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");
        auto hit = ReceiverTypeResolver(doc->environment, &doc->ast, 13, 9).bareFieldHit("engine");
        require(hit.has_value() && hit->owner == "Holder" && hit->type == "Engine" && !hit->isStatic,
            "go(): engine is Holder's field typed Engine");
        require(!ReceiverTypeResolver(doc->environment, &doc->ast, 16, 9).bareFieldHit("engine"),
            "other(Motor engine): the parameter shadows the field");
        require(!ReceiverTypeResolver(doc->environment, &doc->ast, 13, 9).bareFieldHit("Engine"),
            "a class name is never a bare field");
    });

    // === MYT-428: super, cast and Cls::m() receivers ===

    harness.addTest("MYT-428 super.m() and super.f type through the extends bindings", []() {
        const char* src =
            "class Box<T> {\n"                                         // 0
            "    public T value;\n"                                    // 1
            "    public function get(): T { return this.value; }\n"    // 2
            "}\n"                                                      // 3
            "class Apple {}\n"                                         // 4
            "class AppleBox extends Box<Apple> {\n"                    // 5
            "    public function peek(): void {\n"                     // 6
            "        Apple a = super.get();\n"                         // 7
            "        Apple b = super.value;\n"                         // 8
            "    }\n"                                                  // 9
            "}\n";                                                     // 10
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");
        const auto* call = findFirst<ast::nodes::classes::SuperMethodCallNode>(doc->ast);
        const auto* field = findFirst<ast::nodes::classes::SuperMemberAccessNode>(doc->ast);
        require(call != nullptr && field != nullptr, "expected super.get() and super.value");

        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 7, 20);
        require(resolver.resolveTypeName(call) == "Apple",
            "super.get() is Box<Apple>'s get(): Apple, got '" + resolver.resolveTypeName(call) + "'");
        require(resolver.resolveTypeName(field) == "Apple",
            "super.value is Box<Apple>'s T value, got '" + resolver.resolveTypeName(field) + "'");
    });

    harness.addTest("MYT-428 super outside a class stays unresolved", []() {
        const char* src =
            "class Apple {}\n"                                         // 0
            "function f(): void {\n"                                   // 1
            "    Apple a = super.get();\n"                             // 2
            "}\n";                                                     // 3
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");
        const auto* call = findFirst<ast::nodes::classes::SuperMethodCallNode>(doc->ast);
        require(call != nullptr, "expected super.get()");
        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 2, 20);
        require(resolver.resolveTypeName(call).empty(), "no enclosing class: no parent to type against");
    });

    harness.addTest("MYT-428 a cast types as its target type", []() {
        const char* src =
            "class Apple {\n"                                          // 0
            "    public function crunch(): void {}\n"                  // 1
            "}\n"                                                      // 2
            "function peel(Object o): void {\n"                        // 3
            "    ((Apple) o).crunch();\n"                              // 4
            "}\n";                                                     // 5
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");
        const auto* cast = findFirst<ast::nodes::expressions::CastExpression>(doc->ast);
        require(cast != nullptr, "expected ((Apple) o)");
        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 4, 10);
        require(resolver.resolveTypeName(cast) == "Apple", "((Apple) o) is an Apple");
    });

    harness.addTest("MYT-428 a generic cast keeps its type arguments", []() {
        const char* src =
            "class Apple {}\n"                                         // 0
            "class Box<T> {}\n"                                        // 1
            "function peel(Object o): void {\n"                        // 2
            "    Box<Apple> b = (Box<Apple>) o;\n"                     // 3
            "}\n";                                                     // 4
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");
        const auto* cast = findFirst<ast::nodes::expressions::CastExpression>(doc->ast);
        require(cast != nullptr, "expected (Box<Apple>) o");
        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 3, 20);
        require(resolver.resolveTypeName(cast) == "Box<Apple>",
            "(Box<Apple>) o keeps Box<Apple>, got '" + resolver.resolveTypeName(cast) + "'");
    });

    harness.addTest("MYT-428 Cls::m() types as the static method's return", []() {
        const char* src =
            "class Apple {}\n"                                                 // 0
            "class App {\n"                                                    // 1
            "    public static function make(): Apple { return new Apple(); }\n" // 2
            "}\n"                                                              // 3
            "Apple a = App::make();\n";                                        // 4
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");
        const auto* call = findFirst<ast::nodes::functions::FunctionCallNode>(doc->ast);
        require(call != nullptr && call->getFunctionName() == "App::make",
            "expected App::make() to parse as the FunctionCallNode \"App::make\"");
        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 4, 15);
        require(resolver.resolveTypeName(call) == "Apple", "App::make() returns Apple");
    });

    // The compiler and the language server read the same table
    // (BuiltinSignatures.hpp).
    harness.addTest("a call to a builtin native types as what it returns", []() {
        const std::vector<std::pair<std::string, std::string>> calls = {
            {"strLength(\"a\")", "int"}, {"sqrt(4.0)", "float"},
            {"toUpperCase(\"a\")", "string"}, {"compareStrings(\"a\", \"b\")", "int"},
            {"delay(1)", "Promise<void>"}, {"blockOn(one())", "Int"}, {"blockOn<String>(one())", "String"},
        };
        for (const auto& [text, expected] : calls) {
            auto docMgr = makeDocManager("file:///t.mt", "function async one(): Promise<Int> { return new Int(1); }\n" + text + ";\n");
            auto* doc = docMgr->getDocument("file:///t.mt");
            require(doc != nullptr && doc->environment != nullptr, "doc/env missing");
            const std::string name = text.substr(0, text.find_first_of("(<"));
            const ast::nodes::functions::FunctionCallNode* call = nullptr;
            walkAst(doc->ast, [&](const ast::ASTNode* n) {
                const auto* typed = dynamic_cast<const ast::nodes::functions::FunctionCallNode*>(n);
                if (typed && typed->getFunctionName() == name) call = typed;
                return call != nullptr;
            });
            require(call != nullptr, "expected " + text);
            ReceiverTypeResolver resolver(doc->environment, &doc->ast, 1, 1);
            const std::string actual = analysis::typeNameOf(resolver.resolve(call));
            require(actual == expected, text + " types as " + expected + ", got '" + actual + "'");
        }
    });

    harness.addTest("MYT-699 await gives what the promise holds", []() {
        const std::string source =
            "class Task<T> {\n"
            "    private Promise<T> work;\n"
            "    public function async result(): Promise<T> { return await this.work; }\n"
            "}\n"
            "function async one(): Promise<Int> { return new Int(1); }\n"
            "function async maybe(): Promise<Int?> { return null; }\n";
        const std::vector<std::pair<std::string, std::string>> awaits = {
            {"await one()", "Int"}, {"await maybe()", "Int?"}, {"await new Task<String>().result()", "String"},
            {"await delay(1)", "void"}, {"await unknown()", ""}, {"await 5", ""},
        };
        for (const auto& [text, expected] : awaits) {
            auto docMgr = makeDocManager("file:///t.mt", source + text + ";\n");
            auto* doc = docMgr->getDocument("file:///t.mt");
            require(doc != nullptr && doc->environment != nullptr, "doc/env missing");
            const ast::nodes::expressions::AwaitExpression* last = nullptr;
            walkAst(doc->ast, [&](const ast::ASTNode* n) {
                if (const auto* found = dynamic_cast<const ast::nodes::expressions::AwaitExpression*>(n)) last = found;
                return false;
            });
            require(last != nullptr, "expected " + text);
            ReceiverTypeResolver resolver(doc->environment, &doc->ast, 6, 1);
            const auto type = resolver.resolve(last);
            const std::string actual = type ? analysis::typeNameOf(type) : "";
            require(actual == expected, text + " types as '" + expected + "', got '" + actual + "'");
        }
    });

    harness.addTest("a class's own method wins over a builtin native of its name", []() {
        const char* src =
            "class K {\n"                                                        // 0
            "    public function indexOf(string a, string b): float { return 2.5; }\n" // 1
            "    public function go(): void {\n"                                 // 2
            "        indexOf(\"x\", \"y\");\n"                                    // 3
            "    }\n"                                                            // 4
            "}\n";                                                               // 5
        auto docMgr = makeDocManager("file:///t.mt", src);
        auto* doc = docMgr->getDocument("file:///t.mt");
        require(doc != nullptr && doc->environment != nullptr, "doc/env missing");
        const auto* call = findFirst<ast::nodes::functions::FunctionCallNode>(doc->ast);
        require(call != nullptr, "expected indexOf(...)");
        ReceiverTypeResolver resolver(doc->environment, &doc->ast, 3, 12);
        require(analysis::typeNameOf(resolver.resolve(call)) == "float", "K's indexOf returns float");
    });
}

} // namespace mtype::lsp::test
