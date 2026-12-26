#include "ScopeResolverTestSuite.hpp"

#include "../src/analysis/AstPositionIndex.hpp"
#include "../src/analysis/CompletionParse.hpp"
#include "../src/analysis/ReceiverTypeResolver.hpp"
#include "../src/analysis/ScopeResolver.hpp"
#include "../src/analysis/TypeNames.hpp"
#include "../src/analysis/WorkspaceSymbolIndex.hpp"
#include "../src/handlers/CompletionHandler.hpp"
#include "../src/handlers/CompletionScopeProvider.hpp"
#include "../../mType/diagnostics/SourceFileCache.hpp"
#include "CompletionTestHelpers.hpp"

#include <algorithm>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

using analysis::BindingKind;
using analysis::CompletionScope;

// The completion parse at the caret of `marked` and the scope resolved from
// it (which borrows the parse's AST — keep both together).
struct ResolvedScope {
    std::optional<analysis::CompletionParseResult> parse;
    CompletionScope scope;
};

ResolvedScope scopeAt(const std::string& marked,
                      const std::shared_ptr<environment::Environment>& env = nullptr) {
    const auto source = withCaret(marked);
    ResolvedScope resolved;
    resolved.parse = analysis::parseForCompletion(source.text, source.caret.line, source.caret.character);
    require(resolved.parse.has_value(), "the completion parse should place the caret placeholder");
    resolved.scope = analysis::resolveScope(resolved.parse->path, env);
    return resolved;
}

// "<unbound>", "<untyped>" or the binding's type spelling.
std::string typeOf(const CompletionScope& scope, const std::string& name) {
    const auto* binding = scope.find(name);
    if (!binding) return "<unbound>";
    return binding->type ? analysis::typeNameOf(binding->type) : "<untyped>";
}

void requireType(const CompletionScope& scope, const std::string& name, const std::string& expected) {
    const std::string actual = typeOf(scope, name);
    require(actual == expected, "'" + name + "': expected " + expected + ", got " + actual);
}

// Everything a scope says, for a comparison.
std::string spelled(const CompletionScope& scope) {
    std::ostringstream text;
    text << scope.enclosingClass << ' ' << scope.enclosingCallable;
    for (const auto& binding : scope.bindings()) {
        text << ' ' << binding.name << '/' << static_cast<int>(binding.kind) << binding.global << binding.nullable
             << binding.declaration << '/' << binding.initializer << '/'
             << (binding.type ? analysis::typeNameOf(binding.type) : "");
    }
    return text.str();
}

using NodePath = std::vector<const ast::ASTNode*>;

void collectPaths(const ast::ASTNode* node, NodePath& path, std::vector<NodePath>& out) {
    path.push_back(node);
    out.push_back(path);
    forEachChild(node, [&](const ast::ASTNode* child) {
        if (child) collectPaths(child, path, out);
        return false;
    });
    path.pop_back();
}

void requireUnbound(const CompletionScope& scope, const std::string& name) {
    requireType(scope, name, "<unbound>");
}

std::size_t bindingCount(const CompletionScope& scope, const std::string& name) {
    return static_cast<std::size_t>(std::count_if(scope.bindings().begin(), scope.bindings().end(),
        [&](const analysis::ScopeBinding& b) { return b.name == name; }));
}

const char* kClasses =
    "class Dog {\n"
    "    public function bark(): void {}\n"
    "}\n"
    "class Cat {\n"
    "    public function meow(): void {}\n"
    "}\n"
    "class MyErr {\n"
    "    public function code(): int { return 1; }\n"
    "}\n";

std::string withClasses(const std::string& body) {
    return std::string(kClasses) + body;
}

void registerDeclarationOrderTests(LspTestHarness& harness) {
    harness.addTest("MYT-427 a local declared before the caret is offered, one after it is not", []() {
        auto r = scopeAt(withClasses("function main(): void {\n    Dog before = new Dog();\n    |\n"
                                     "    Dog after = new Dog();\n}\n"));
        requireType(r.scope, "before", "Dog");
        requireUnbound(r.scope, "after");
    });

    harness.addTest("MYT-427 a declaration's own initializer can't see it", []() {
        auto r = scopeAt(withClasses("function main(): void {\n    Dog d = |\n}\n"));
        requireUnbound(r.scope, "d");
    });

    harness.addTest("MYT-427 a global declared before a function is visible in it, one after is not", []() {
        auto r = scopeAt("int before = 1;\nfunction f(): void {\n    |\n}\nint after = 2;\n");
        requireType(r.scope, "before", "int");
        require(r.scope.find("before")->global, "a top-level variable is a global");
        requireUnbound(r.scope, "after");
    });

    harness.addTest("MYT-427 top-level code sees every earlier global", []() {
        auto r = scopeAt("int g1 = 1;\nfunction f(): void {}\nstring g2 = \"x\";\n|\n");
        requireType(r.scope, "g1", "int");
        requireType(r.scope, "g2", "string");
    });
}

void registerBlockScopeTests(LspTestHarness& harness) {
    harness.addTest("MYT-427 an if-block local is visible inside the block", []() {
        auto r = scopeAt("function main(): void {\n    if (true) {\n        int inside = 1;\n        |\n    }\n}\n");
        requireType(r.scope, "inside", "int");
    });

    harness.addTest("MYT-427 an if-block local is not visible after the block", []() {
        auto r = scopeAt("function main(): void {\n    if (true) {\n        int inside = 1;\n    }\n    |\n}\n");
        requireUnbound(r.scope, "inside");
    });

    harness.addTest("MYT-427 the else branch doesn't see the then branch's locals", []() {
        auto r = scopeAt("function main(): void {\n    if (true) {\n        int thenOnly = 1;\n"
                         "    } else {\n        |\n    }\n}\n");
        requireUnbound(r.scope, "thenOnly");
    });

    harness.addTest("MYT-427 a bare block's locals are not visible after it", []() {
        // Deliberate deviation: the compiler leaks them (StatementCompiler::compileBlock).
        auto r = scopeAt("function main(): void {\n    {\n        int a = 1;\n    }\n    |\n}\n");
        requireUnbound(r.scope, "a");
    });

    harness.addTest("MYT-427 all switch cases share one scope", []() {
        auto r = scopeAt("function f(int k): void {\n    switch (k) {\n        case 1:\n            int a = 10;\n"
                         "            break;\n        case 2:\n            |\n            break;\n    }\n}\n");
        requireType(r.scope, "a", "int");
        requireType(r.scope, "k", "int");
    });

    harness.addTest("MYT-427 a try block's locals are not visible in its catch", []() {
        auto r = scopeAt(withClasses("function main(): void {\n    try {\n        int t = 1;\n"
                                     "    } catch (MyErr e) {\n        |\n    }\n}\n"));
        requireUnbound(r.scope, "t");
    });
}

void registerLoopTests(LspTestHarness& harness) {
    harness.addTest("MYT-427 a for-init variable is visible in the body", []() {
        auto r = scopeAt("function main(): void {\n    for (int i = 0; i < 3; i = i + 1) {\n        |\n    }\n}\n");
        requireType(r.scope, "i", "int");
        require(r.scope.find("i")->kind == BindingKind::LoopVariable, "i is a loop variable");
    });

    harness.addTest("MYT-427 a for-init variable is visible in the condition", []() {
        auto r = scopeAt("function main(): void {\n    for (int i = 0; i < |; i = i + 1) {\n    }\n}\n");
        requireType(r.scope, "i", "int");
    });

    harness.addTest("MYT-427 a for-init variable is not visible after the loop or in its own init", []() {
        auto after = scopeAt("function main(): void {\n    for (int i = 0; i < 3; i = i + 1) {\n    }\n    |\n}\n");
        requireUnbound(after.scope, "i");
        auto init = scopeAt("function main(): void {\n    for (int i = |; i < 3; i = i + 1) {\n    }\n}\n");
        requireUnbound(init.scope, "i");
    });

    harness.addTest("MYT-427 a for-each variable is visible only inside the body", []() {
        const std::string head = withClasses("function main(): void {\n    Dog[] dogs = [new Dog()];\n");
        auto body = scopeAt(head + "    for (Dog each : dogs) {\n        |\n    }\n}\n");
        requireType(body.scope, "each", "Dog");
        requireType(body.scope, "dogs", "Dog[]");
        auto collection = scopeAt(head + "    for (Dog each : |) {\n    }\n}\n");
        requireUnbound(collection.scope, "each");
        requireType(collection.scope, "dogs", "Dog[]");
        auto after = scopeAt(head + "    for (Dog each : dogs) {\n    }\n    |\n}\n");
        requireUnbound(after.scope, "each");
    });
}

void registerBindingKindTests(LspTestHarness& harness) {
    harness.addTest("MYT-427 a catch variable resolves its type inside the catch only", []() {
        auto inside = scopeAt(withClasses("function main(): void {\n    try {\n    } catch (MyErr e) {\n"
                                          "        |\n    }\n}\n"));
        requireType(inside.scope, "e", "MyErr");
        require(inside.scope.find("e")->kind == BindingKind::CatchVariable, "e is a catch variable");
        auto after = scopeAt(withClasses("function main(): void {\n    try {\n    } catch (MyErr e) {\n"
                                         "    }\n    |\n}\n"));
        requireUnbound(after.scope, "e");
    });

    harness.addTest("MYT-427 lambda parameters are bound, typed or not, and outer locals stay visible", []() {
        auto typed = scopeAt(withClasses("function main(): void {\n    Dog outer = new Dog();\n"
                                         "    Function f = (d: Dog) -> {\n        |\n    };\n}\n"));
        requireType(typed.scope, "d", "Dog");
        require(typed.scope.find("d")->kind == BindingKind::LambdaParameter, "d is a lambda parameter");
        requireType(typed.scope, "outer", "Dog");
        requireUnbound(typed.scope, "f");
        auto untyped = scopeAt("function main(): void {\n    Function f = x -> {\n        |\n    };\n}\n");
        requireType(untyped.scope, "x", "<untyped>");
    });

    harness.addTest("MYT-427 function and method parameters are bound with their types", []() {
        auto fn = scopeAt(withClasses("function f(Dog p, int n): void {\n    |\n}\n"));
        requireType(fn.scope, "p", "Dog");
        requireType(fn.scope, "n", "int");
        require(fn.scope.find("p")->kind == BindingKind::Parameter, "p is a parameter");
        auto method = scopeAt("class Car {\n    public function drive(int speed): void {\n        |\n    }\n}\n");
        requireType(method.scope, "speed", "int");
        require(method.scope.enclosingClass != nullptr && method.scope.enclosingCallable != nullptr,
            "the method's class and callable are known");
    });

    harness.addTest("MYT-427 constructor parameters are bound in the body and in `: super(...)`", []() {
        const std::string base = "class Base {\n    public constructor(int n) {}\n}\n";
        auto body = scopeAt(base + "class Dog extends Base {\n    public constructor(int size) : super(size) {\n"
                                   "        |\n    }\n}\n");
        requireType(body.scope, "size", "int");
        auto init = scopeAt(base + "class Dog extends Base {\n    public constructor(int size) : super(|) {\n"
                                   "    }\n}\n");
        requireType(init.scope, "size", "int");
    });

    harness.addTest("MYT-427 a match type pattern binds its variable in that arm", []() {
        auto r = scopeAt(withClasses("function f(Dog x): void {\n    match (x) {\n        case Dog d -> {\n"
                                     "            |\n        }\n        default -> {\n        }\n    }\n}\n"));
        requireType(r.scope, "d", "Dog");
        require(r.scope.find("d")->kind == BindingKind::PatternVariable, "d is a pattern variable");
    });
}

void registerShadowingTests(LspTestHarness& harness) {
    harness.addTest("MYT-427 an inner name shadows an outer one", []() {
        auto r = scopeAt(withClasses("function f(Dog x): void {\n    if (true) {\n        Cat x = new Cat();\n"
                                     "        |\n    }\n}\n"));
        requireType(r.scope, "x", "Cat");
        const auto visible = r.scope.visible();
        require(std::count_if(visible.begin(), visible.end(),
                    [](const analysis::ScopeBinding* b) { return b->name == "x"; }) == 1,
            "only the innermost x is visible");
    });

    harness.addTest("MYT-427 another function's locals never leak in", []() {
        auto r = scopeAt(withClasses("function a(): void {\n    Dog secret = new Dog();\n}\n"
                                     "function b(): void {\n    |\n}\n"));
        requireUnbound(r.scope, "secret");
    });
}

void registerUntypedAssignmentTests(LspTestHarness& harness) {
    harness.addTest("MYT-427 an untyped first assignment declares a local typed by its value", []() {
        auto r = scopeAt(withClasses("function main(): void {\n    x = new Dog();\n    n = 5;\n    s = \"a\";\n"
                                     "    e = x;\n    |\n}\n"));
        requireType(r.scope, "x", "Dog");
        requireType(r.scope, "n", "int");
        requireType(r.scope, "s", "string");
        requireType(r.scope, "e", "Dog");
    });

    harness.addTest("MYT-427 an untyped top-level assignment declares nothing", []() {
        auto r = scopeAt("y = 5;\n|\n");
        requireUnbound(r.scope, "y");
    });

    harness.addTest("MYT-427 reassigning an existing local declares nothing new", []() {
        auto r = scopeAt("function main(): void {\n    int z = 1;\n    z = 2;\n    |\n}\n");
        require(bindingCount(r.scope, "z") == 1, "z should be bound once");
        requireType(r.scope, "z", "int");
    });

    harness.addTest("MYT-427 assigning a field inside a method declares nothing", []() {
        auto r = scopeAt("class Dog {\n    private int age;\n    public function grow(): void {\n"
                         "        age = 3;\n        |\n    }\n}\n");
        requireUnbound(r.scope, "age");
    });

    harness.addTest("MYT-427 a compound assignment declares nothing", []() {
        auto r = scopeAt("function main(): void {\n    y += 1;\n    |\n}\n");
        requireUnbound(r.scope, "y");
    });
}

void registerResolverTests(LspTestHarness& harness) {
    harness.addTest("MYT-427 ReceiverTypeResolver takes the innermost binding from the scope", []() {
        auto r = scopeAt(withClasses("function f(Dog x): void {\n    if (true) {\n        Cat x = new Cat();\n"
                                     "        |\n    }\n}\n"));
        const ReceiverTypeResolver resolver(nullptr, nullptr, 0, 0, &r.scope);
        require(analysis::typeNameOf(resolver.lookupVariableType("x")) == "Cat", "x should be the inner Cat");
    });

    harness.addTest("MYT-427 an untyped binding shadows the enclosing class's field", []() {
        const std::string marked = withClasses("class Owner {\n    public Dog pal;\n    public function m(): void {\n"
                                               "        Function f = pal -> {\n            |\n        };\n    }\n}\n");
        const auto source = withCaret(marked);
        auto docMgr = makeDocManager("file:///test/scope_shadow_field.mt", source.text);
        auto env = docMgr->getDocument("file:///test/scope_shadow_field.mt")->environment;
        auto r = scopeAt(marked, env);
        const ReceiverTypeResolver resolver(env, nullptr, 0, 0, &r.scope);
        require(resolver.lookupVariableType("pal") == nullptr, "the untyped lambda parameter shadows the field");
    });

    harness.addTest("MYT-427 a bare field resolves through the scope's enclosing class", []() {
        const std::string marked = "class Engine {\n    public function start(): void {}\n}\nclass Car {\n"
                                   "    public Engine engine;\n    public function drive(): void {\n        |\n"
                                   "    }\n}\n";
        const auto source = withCaret(marked);
        auto docMgr = makeDocManager("file:///test/scope_field.mt", source.text);
        auto env = docMgr->getDocument("file:///test/scope_field.mt")->environment;
        auto r = scopeAt(marked, env);
        // No document AST: only the scope can place the caret in Car.drive.
        const ReceiverTypeResolver resolver(env, nullptr, 0, 0, &r.scope);
        require(analysis::typeNameOf(resolver.lookupVariableType("engine")) == "Engine",
            "the bare field `engine` should resolve to Engine");
    });
}

void registerGeneralCompletionTests(LspTestHarness& harness) {
    harness.addTest("MYT-427 every binding kind is offered as a typed variable", []() {
        auto items = completeMarked("file:///test/scope_all_kinds.mt", withClasses(
            "int g = 1;\n"
            "function f(Dog p, int n): void {\n"
            "    Dog local = new Dog();\n"
            "    inferred = new Cat();\n"
            "    Dog[] dogs = [local];\n"
            "    for (int i = 0; i < n; i = i + 1) {\n"
            "        for (Dog each : dogs) {\n"
            "            try {\n"
            "            } catch (MyErr e) {\n"
            "                Function fn = (q: Dog) -> {\n"
            "                    |\n"
            "                };\n"
            "            }\n"
            "        }\n"
            "    }\n"
            "}\n"));
        const std::vector<std::pair<std::string, std::string>> expected = {
            {"g", "int"}, {"p", "Dog"}, {"n", "int"}, {"local", "Dog"}, {"inferred", "Cat"},
            {"dogs", "Dog[]"}, {"i", "int"}, {"each", "Dog"}, {"e", "MyErr"}, {"q", "Dog"}};
        for (const auto& [name, type] : expected) {
            const auto* item = findItemWithLabel(items, name);
            require(item != nullptr, "expected '" + name + "' in the completion list");
            require(item->kind == static_cast<int>(CompletionItemKind::Variable), "'" + name + "' should be a Variable");
            require(item->detail.value_or("") == type,
                "'" + name + "': expected detail " + type + ", got " + item->detail.value_or("<none>"));
        }
        require(!hasItemWithLabel(items, "fn"), "the lambda's own target is not in scope yet");
    });

    harness.addTest("MYT-427 a document that never parsed still offers its locals", []() {
        const std::string uri = "file:///test/scope_never_parsed.mt";
        const auto source = withCaret("function f(): void {\n    Dog d = new Dog();\n    |");
        auto docMgr = makeDocManager(uri, source.text);
        require(docMgr->getDocument(uri)->ast.empty(), "precondition: the document never parsed");
        CompletionHandler handler(docMgr.get());
        const auto items = handler.handleCompletion(uri, source.caret);  // findItemWithLabel points into it
        const auto* item = findItemWithLabel(items, "d");
        require(item && item->detail.value_or("") == "Dog", "expected local 'd' typed Dog");
    });

    harness.addTest("MYT-427 a local doesn't hide a workspace auto-import of the same name", []() {
        DocumentManager docMgr;
        const std::string uri = "file:///test/scope_autoimport.mt";
        const auto source = withCaret("function main(): void {\n    int helper = 1;\n    hel|\n}\n");
        docMgr.openDocument(uri, source.text, 1);
        auto wsIndex = std::make_shared<analysis::WorkspaceSymbolIndex>();
        wsIndex->reindexFile("file:///test/lib/Helper.mt", "class Helper {\n}\n");
        CompletionHandler handler(&docMgr, wsIndex);
        auto items = handler.handleCompletion(uri, source.caret);
        require(hasItemWithKind(items, "helper", static_cast<int>(CompletionItemKind::Variable)),
            "expected the local 'helper'");
        require(findAutoImportItem(items, "Helper") != nullptr, "expected the 'Helper' auto-import");
    });
}

void registerMemberCompletionTests(LspTestHarness& harness) {
    harness.addTest("MYT-427 member completion types a local the last good parse never saw", []() {
        const std::string good = withClasses("function foo(Dog x): void {}\nfunction main(): void {\n}\n");
        auto items = completeAfterEdit("file:///test/scope_fresh_local.mt", good, withClasses(
            "function foo(Dog x): void {}\nfunction main(): void {\n    Dog fresh = new Dog();\n"
            "    foo(fresh.|\n}\n"));
        require(hasItemWithLabel(items, "bark"), "expected Dog's 'bark' on the unclosed `foo(fresh.`");
    });

    harness.addTest("MYT-427 member completion never types a local from another function", []() {
        const std::string head = withClasses("function a(): void {\n    Dog secret = new Dog();\n}\n");
        auto items = completeAfterEdit("file:///test/scope_secret.mt",
            head + "function b(): void {\n    secret.bark();\n}\n",
            head + "function b(): void {\n    secret.|\n}\n");
        require(items.empty(), "`secret` is not in scope in b()");
    });

    harness.addTest("MYT-427 member completion types a catch variable", []() {
        const std::string head = withClasses("function main(): void {\n    try {\n    } catch (MyErr e) {\n");
        auto items = completeAfterEdit("file:///test/scope_catch.mt",
            head + "        e.code();\n    }\n}\n", head + "        e.|\n    }\n}\n");
        require(hasItemWithLabel(items, "code"), "expected MyErr's 'code' on `e.`");
    });

    harness.addTest("MYT-427 member completion types a lambda parameter", []() {
        const std::string head = withClasses("function main(): void {\n    Function f = (d: Dog) -> {\n");
        auto items = completeAfterEdit("file:///test/scope_lambda.mt",
            head + "        d.bark();\n    };\n}\n", head + "        d.|\n    };\n}\n");
        require(hasItemWithLabel(items, "bark"), "expected Dog's 'bark' on `d.`");
    });

    harness.addTest("MYT-427 member completion on an array local in a never-parsed document", []() {
        auto items = completeMarked("file:///test/scope_array.mt", "int[] xs = [1, 2];\nxs.|");
        require(hasItemWithLabel(items, "length"), "expected the array's 'length'");
    });
}

void registerStateTests(LspTestHarness& harness) {
    harness.addTest("MYT-427 completion has no side effects on the document or the source cache", []() {
        const std::string uri = "file:///test/scope_no_side_effects.mt";
        const auto source = withCaret(withClasses("function main(): void {\n    Dog d = new Dog();\n    |\n}\n"));
        auto docMgr = makeDocManager(uri, source.text);
        const auto* doc = docMgr->getDocument(uri);
        auto& cache = diagnostics::SourceFileCache::instance();
        const auto generation = doc->parseGeneration;
        const auto* root = doc->ast.empty() ? nullptr : doc->ast.front().get();
        const auto diagnosticCount = doc->diagnostics.size();
        const auto lineCount = cache.getLineCount(uri);
        const auto firstLine = cache.getLine(uri, 1);

        CompletionHandler handler(docMgr.get());
        require(hasItemWithLabel(handler.handleCompletion(uri, source.caret), "d"), "expected local 'd'");

        require(doc->parseGeneration == generation, "the document must not be re-parsed");
        require((doc->ast.empty() ? nullptr : doc->ast.front().get()) == root, "the document AST must not change");
        require(doc->diagnostics.size() == diagnosticCount, "the diagnostics must not change");
        require(cache.getLineCount(uri) == lineCount && cache.getLine(uri, 1) == firstLine,
            "the document's cached source must not change");
        require(cache.getLineCount(analysis::kCompletionScratchPath) == 0, "the scratch path must be dropped");
    });

    harness.addTest("MYT-427 the scope provider caches per caret and document parse", []() {
        const std::string uri = "file:///test/scope_cache.mt";
        const std::string text = "function main(): void {\n    int a = 1;\n    \n}\n";
        auto docMgr = makeDocManager(uri, text);
        CompletionScopeProvider provider(docMgr.get());
        const auto first = provider.contextAt(uri, {2, 4});
        require(first != nullptr, "expected a completion context");
        require(provider.contextAt(uri, {2, 4}) == first, "the same caret reuses the context");
        require(provider.contextAt(uri, {1, 14}) != first, "another caret builds a new context");
        docMgr->updateDocument(uri, text + "\n", 2);
        require(provider.contextAt(uri, {2, 4}) != first, "a re-parse builds a new context");
    });
}

// A script with every node that opens a scope or declares a name.
const char* const kEveryScope = R"(int first = 1;
class Shape {
    private int sides = 3;
    public constructor(int sides) { this.sides = sides; }
    public function area(int[] widths): int {
        total = 0;
        for (int width : widths) { twice = width * 2; total = total + twice; }
        for (int i = 0; i < 3; i++) { total = total + i; }
        return total;
    }
}
string second = "two";
function pick(int which, int first): int {
    copy = which + first;
    switch (copy) {
        case 1: int one = 1; copy = one; break;
        case 2: two = 2; one = 4; copy = two + one; break;
        default: int other = 3; copy = other;
    }
    if (copy > 1) { int inner = copy; copy = inner; } else { string inner = "x"; }
    try { int risky = copy; } catch (Exception problem) { print(problem); }
    while (copy > 0) { step = 1; copy = copy - step; }
    match (copy) { case 1 -> { int hit = 1; copy = hit; } default -> { copy = 0; } }
    return copy;
}
if (first > 0) { int hidden = first; print(hidden); }
float third = 3.0;
print(first + third);
)";

void registerWalkTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 one walk over a document finds the scopes resolveScope finds", []() {
        const std::string uri = "file:///test/scope_walk.mt";
        auto docMgr = makeDocManager(uri, kEveryScope);
        const auto doc = docMgr->getDocument(uri);
        require(doc && doc->isParsed && !doc->ast.empty(), "the script should parse");
        std::vector<NodePath> paths;
        for (const auto& root : doc->ast) {
            NodePath path;
            collectPaths(root.get(), path, paths);
        }
        require(paths.size() > 120, "expected every node, got " + std::to_string(paths.size()));

        // In source order, back again, and jumping between far places.
        std::vector<NodePath> visits = paths;
        visits.insert(visits.end(), paths.rbegin(), paths.rend());
        for (std::size_t i = 0; i < paths.size(); ++i) visits.push_back(paths[i * 37 % paths.size()]);
        analysis::ScopeResolver walk(doc->environment);
        std::size_t shadowed = 0;
        for (std::size_t i = 0; i < visits.size(); ++i) {
            const std::string expected = spelled(analysis::resolveScope(visits[i], doc->environment));
            const std::string actual = spelled(walk.at(visits[i]));
            require(actual == expected, "visit " + std::to_string(i) + ": expected " + expected + "\ngot " + actual);
            // By name the innermost one, as a look at all of them finds it.
            const auto& all = walk.at(visits[i]).bindings();
            for (const auto& binding : all) {
                const auto last = std::find_if(all.rbegin(), all.rend(),
                                               [&](const analysis::ScopeBinding& b) { return b.name == binding.name; });
                require(walk.at(visits[i]).find(binding.name) == &*last, "visit " + std::to_string(i) + ": " + binding.name);
                if (&*last != &binding) ++shadowed;
            }
        }
        require(shadowed > 0, "a name should hide another one somewhere");
    });
}

} // namespace

void ScopeResolverTestSuite::registerTests(LspTestHarness& harness) {
    // === DECLARATION ORDER AND GLOBALS ===
    registerDeclarationOrderTests(harness);
    // === BLOCK SCOPES ===
    registerBlockScopeTests(harness);
    // === LOOPS ===
    registerLoopTests(harness);
    // === CATCH, LAMBDA, PARAMETERS, MATCH ===
    registerBindingKindTests(harness);
    // === SHADOWING ===
    registerShadowingTests(harness);
    // === UNTYPED FIRST ASSIGNMENT ===
    registerUntypedAssignmentTests(harness);
    // === RECEIVER TYPE RESOLVER WITH A SCOPE ===
    registerResolverTests(harness);
    // === END TO END: GENERAL COMPLETION ===
    registerGeneralCompletionTests(harness);
    // === END TO END: MEMBER COMPLETION ===
    registerMemberCompletionTests(harness);
    // === STATE ===
    registerStateTests(harness);
    // === ONE WALK OVER A DOCUMENT ===
    registerWalkTests(harness);
}

} // namespace mtype::lsp::test
