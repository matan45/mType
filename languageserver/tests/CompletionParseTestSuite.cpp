#include "CompletionParseTestSuite.hpp"

#include "../src/analysis/AstPositionIndex.hpp"
#include "../src/analysis/CompletionParse.hpp"
#include "../src/analysis/CompletionReceiver.hpp"
#include "../src/handlers/CompletionHandler.hpp"
#include "../../mType/ast/nodes/classes/MemberAccessNode.hpp"
#include "../../mType/ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../mType/ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../mType/ast/nodes/expressions/LambdaNode.hpp"
#include "../../mType/ast/nodes/expressions/VariableNode.hpp"
#include "../../mType/ast/nodes/functions/FunctionCallNode.hpp"
#include "../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../mType/diagnostics/SourceFileCache.hpp"
#include "../../mType/lexer/Lexer.hpp"
#include "../../mType/parser/Parser.hpp"
#include "../../mType/services/ImportManager.hpp"
#include "../src/utils/MemoryFileReader.hpp"
#include "CompletionTestHelpers.hpp"

#include <algorithm>
#include <chrono>
#include <functional>
#include <future>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace mtype::lsp::test {

namespace {

using analysis::CompletionParseResult;
using analysis::CompletionVariant;

std::optional<CompletionParseResult> parseMarked(const std::string& marked) {
    const auto source = withCaret(marked);
    return analysis::parseForCompletion(source.text, source.caret.line, source.caret.character);
}

template <typename Node>
const Node* placeholderAs(const std::optional<CompletionParseResult>& result) {
    return result ? dynamic_cast<const Node*>(result->placeholder()) : nullptr;
}

template <typename Node>
bool pathContains(const CompletionParseResult& result) {
    return std::any_of(result.path.begin(), result.path.end(),
        [](const ast::ASTNode* n) { return dynamic_cast<const Node*>(n) != nullptr; });
}

std::string variantName(const std::optional<CompletionParseResult>& result) {
    if (!result) return "nullopt";
    switch (result->variant) {
    case CompletionVariant::Bare: return "Bare";
    case CompletionVariant::Semicolon: return "Semicolon";
    case CompletionVariant::Call: return "Call";
    case CompletionVariant::CutAndClose: return "CutAndClose";
    case CompletionVariant::LineBlanked: return "LineBlanked";
    case CompletionVariant::LineCut: return "LineCut";
    }
    return "?";
}

std::vector<std::string> cachedLines(const std::string& path) {
    auto& cache = diagnostics::SourceFileCache::instance();
    std::vector<std::string> lines;
    const int count = static_cast<int>(cache.getLineCount(path));
    for (int line = 1; line <= count; ++line) lines.push_back(cache.getLine(path, line).value_or(""));
    return lines;
}

// Same watchdog as TypeGraphTestSuite: a hang fails instead of stalling the run.
template <typename Fn>
bool finishesWithin(std::chrono::milliseconds limit, Fn fn) {
    auto done = std::make_shared<std::promise<void>>();
    auto future = done->get_future();
    std::thread([done, fn]() mutable {
        fn();
        done->set_value();
    }).detach();
    return future.wait_for(limit) == std::future_status::ready;
}

const char* kDogClass =
    "class Dog {\n"
    "    public function bark(): void {}\n"
    "}\n";

// A 3,000-line document: Dog plus 100 thirty-line functions (101 top-level
// statements). The last function ends with `tail` as its final statement line.
std::string largeFixture(const std::string& tail) {
    std::string source = kDogClass;
    for (int f = 0; f < 100; ++f) {
        source += "function f" + std::to_string(f) + "(Dog p, int n): void {\n";
        for (int i = 0; i < 27; ++i) {
            source += "    int v" + std::to_string(i) + " = n + " + std::to_string(i) + ";\n";
        }
        source += (f == 99) ? tail + "\n" : "    p.bark();\n";
        source += "}\n";
    }
    return source;
}

double elapsedMs(const std::function<void()>& work) {
    const auto start = std::chrono::steady_clock::now();
    work();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}

// One lexer and parser run over `text`: the unit completion is measured in.
void parseOnce(const std::string& text) {
    auto reader = std::make_unique<MemoryFileReader>();
    reader->setContent("file:///test/reference.mt", text);
    lexer::Lexer lexer("file:///test/reference.mt", std::move(reader));
    parser::Parser parser(lexer, std::make_unique<services::ImportManager>(), parser::ImportAliasMode::AsWritten);
    require(parser.parseProgram() != nullptr, "the reference text should parse");
}

double median(std::vector<double> samples) {
    std::sort(samples.begin(), samples.end());
    return samples[samples.size() / 2];
}

// How long a full completion request at the caret of `brokenMarked` takes, in
// parses of the document. Each run times one parse and then one request, so
// both meet the same clock speed and load, and the median of the runs' ratios
// drops the ones the system interrupted. Runs are added while the median is
// over `budget`: noise averages out, a regression stays. Each request has a
// fresh handler (no completion-parse cache hit).
//
// The editor flow: the document last parsed as the complete large fixture,
// then the user typed the broken tail. Each answer must list `expectedLabel`.
double completionParses(const std::string& brokenMarked, double budget, const std::string& expectedLabel = "bark") {
    const auto source = withCaret(brokenMarked);
    const std::string complete = largeFixture("    p.bark();");
    auto docMgr = makeDocManager("file:///test/large.mt", complete);
    require(docMgr->updateDocument("file:///test/large.mt", source.text, 2) == UpdateResult::Applied,
        "the broken edit should apply");
    std::vector<double> ratios;
    while (ratios.size() < 15 || (ratios.size() < 75 && median(ratios) > budget)) {
        const double parseMs = elapsedMs([&]() { parseOnce(complete); });
        CompletionHandler handler(docMgr.get());
        std::vector<CompletionItem> items;
        ratios.push_back(elapsedMs([&]() {
            items = handler.handleCompletion("file:///test/large.mt", source.caret);
        }) / parseMs);
        require(hasItemWithLabel(items, expectedLabel), "the large fixture's answer should list " + expectedLabel);
    }
    return median(ratios);
}

// The watchdog thread may outlive the test, so it owns its results; a failed
// require inside it is carried out as text, never thrown across the thread
// boundary.
void requireLatency(const std::string& what, const std::string& brokenMarked, double budget,
                    const std::string& expectedLabel = "bark") {
    struct Outcome { double parses = 0; std::string error; };
    auto outcome = std::make_shared<Outcome>();
    const bool finished = finishesWithin(std::chrono::seconds(60), [=]() {
        try {
            outcome->parses = completionParses(brokenMarked, budget, expectedLabel);
        } catch (const std::exception& e) {
            outcome->error = e.what();
        }
    });
    require(finished, "completion on the large fixture did not finish within 60 s");
    require(outcome->error.empty(), outcome->error);
    const std::string measured = what + " took the time of " + std::to_string(outcome->parses) + " parses of the document (budget " + std::to_string(budget) + ")";
    std::cout << "    [latency] 3,000 lines: " << measured << "\n";
    require(outcome->parses < budget, measured);
}

void registerVariantTests(LspTestHarness& harness) {
    harness.addTest("MYT-427 `d.` at the end of a line parses with a `;` as a member of d", []() {
        auto result = parseMarked(std::string(kDogClass)
            + "function main(): void {\n    Dog d = new Dog();\n    d.|\n}\n");
        require(variantName(result) == "Semicolon", "expected Semicolon, got " + variantName(result));
        const auto* access = placeholderAs<ast::nodes::classes::MemberAccessNode>(result);
        require(access != nullptr, "the placeholder should be a member access");
        const auto* object = dynamic_cast<const ast::nodes::expressions::VariableNode*>(access->getObject());
        require(object && object->getName() == "d", "the member access should be on `d`");
    });

    harness.addTest("MYT-427 an unclosed `foo(a.` parses by cutting at the caret and closing", []() {
        auto result = parseMarked(std::string(kDogClass)
            + "function foo(Dog x): void {}\nfunction main(): void {\n    Dog a = new Dog();\n"
              "    foo(a.|\n    int y = 2;\n}\n");
        require(variantName(result) == "CutAndClose", "expected CutAndClose, got " + variantName(result));
        require(placeholderAs<ast::nodes::classes::MemberAccessNode>(result) != nullptr,
            "the placeholder should be a member access");
        require(pathContains<ast::nodes::functions::FunctionCallNode>(*result), "the path should pass foo(...)");
    });

    harness.addTest("MYT-427 a complete line parses with the placeholder alone", []() {
        auto result = parseMarked("function main(): void {\n    int a = 1;\n    foo(a, |);\n}\n");
        require(variantName(result) == "Bare", "expected Bare, got " + variantName(result));
        require(placeholderAs<ast::nodes::expressions::VariableNode>(result) != nullptr,
            "the placeholder should be a variable");
    });

    harness.addTest("MYT-427 the placeholder joins the identifier around the caret", []() {
        auto result = parseMarked("function main(): void {\n    fo|o();\n}\n");
        const auto* call = placeholderAs<ast::nodes::functions::FunctionCallNode>(result);
        require(call != nullptr, "expected a function call holding the placeholder");
        require(call->getFunctionName() == std::string("fo") + analysis::kCompletionPlaceholder + "o",
            "got '" + call->getFunctionName() + "'");
    });

    harness.addTest("MYT-427 a variant that puts the placeholder in a declaration is rejected", []() {
        // Bare reads `preP\n y = 1;` as the declaration `preP y = 1;`.
        auto result = parseMarked("function main(): void {\n    pre|\n    y = 1;\n}\n");
        require(result && result->variant != CompletionVariant::Bare, "Bare must be rejected, got "
            + variantName(result));
        require(placeholderAs<ast::nodes::expressions::VariableNode>(result) != nullptr,
            "the placeholder should be a variable");
    });

    harness.addTest("MYT-427 `super.` in a method names a super member", []() {
        auto result = parseMarked("class Animal {\n    public function speak(): void {}\n}\n"
            "class Dog extends Animal {\n    public function bark(): void {\n        super.|\n    }\n}\n");
        require(placeholderAs<ast::nodes::classes::SuperMemberAccessNode>(result)
                || placeholderAs<ast::nodes::classes::SuperMethodCallNode>(result),
            "expected a super member, got variant " + variantName(result));
    });

    harness.addTest("MYT-427 a lambda block body inside an unclosed call closes cleanly", []() {
        auto result = parseMarked(std::string(kDogClass)
            + "function main(): void {\n    Dog[] xs = [new Dog()];\n    xs.forEach(x -> {\n        x.|");
        require(variantName(result) == "CutAndClose", "expected CutAndClose, got " + variantName(result));
        require(pathContains<ast::nodes::expressions::LambdaNode>(*result), "the path should pass the lambda");
    });
}

void registerNoPlaceholderTests(LspTestHarness& harness) {
    harness.addTest("MYT-427 naming a new variable has no placeholder in a reference position", []() {
        auto result = parseMarked(std::string(kDogClass) + "function main(): void {\n    Dog |\n}\n");
        require(!result, "expected nullopt, got " + variantName(result));
    });

    harness.addTest("MYT-427 a caret inside a string has no placeholder", []() {
        auto result = parseMarked("function main(): void {\n    string s = \"ab|c\";\n}\n");
        require(!result, "expected nullopt, got " + variantName(result));
    });

    harness.addTest("MYT-427 a caret in a class-member position has no placeholder", []() {
        auto result = parseMarked("class Dog {\n    |\n}\n");
        require(!result, "expected nullopt, got " + variantName(result));
    });

    harness.addTest("MYT-427 a position past the end of the text has no completion parse", []() {
        require(!analysis::parseForCompletion("int a = 1;\n", 5, 0), "line 5 doesn't exist");
        require(!analysis::parseForCompletion("int a = 1;", 1, 0), "no line after the last one");
    });
}

// MYT-533 — parseCurrentText: the current text's declarations for a caret no
// placeholder can reach; the caret's line blanked, else the text above it.
void registerCurrentTextTests(LspTestHarness& harness) {
    harness.addTest("MYT-533 parseCurrentText blanks the caret's line", []() {
        const std::string text = "class Fresh {}\nclass B extends \nfunction f(): void {}\n";
        auto result = analysis::parseCurrentText(text, 1);
        require(variantName(result) == "LineBlanked", "expected LineBlanked, got " + variantName(result));
        require(result->path.empty(), "no placeholder, so no path");
    });

    harness.addTest("MYT-533 parseCurrentText falls back to the text above the caret's line", []() {
        const std::string text = "class Fresh {}\nclass B extends  {\n}\n";
        auto result = analysis::parseCurrentText(text, 1);
        require(variantName(result) == "LineCut", "the blanked text keeps a stray `}`: expected LineCut, got "
            + variantName(result));
    });

    harness.addTest("MYT-533 parseCurrentText closes the brackets open above the caret's line", []() {
        auto inBody = analysis::parseCurrentText(
            "class Dog {\n"
            "    public function bark(): void {\n"
            "        int n = 1;\n"
            "        Fre\n", 3);
        require(variantName(inBody) == "LineCut", "the open class and method close: expected LineCut, got "
            + variantName(inBody));

        auto midStatement = analysis::parseCurrentText(
            "class Dog {\n"
            "    public function bark(): void {\n"
            "        x(a,\n"
            "    }\n", 3);
        require(!midStatement, "the line above ends mid-argument-list (`x(a,`): expected nullopt, got "
            + variantName(midStatement));
    });

    harness.addTest("MYT-533 parseCurrentText past the end of the text is nullopt", []() {
        require(!analysis::parseCurrentText("class A {}\n", 5), "line 5 does not exist");
    });
}

void registerPathTests(LspTestHarness& harness) {
    harness.addTest("MYT-427 the path runs from the program to the placeholder through real children", []() {
        auto result = parseMarked(std::string(kDogClass)
            + "function main(): void {\n    if (true) {\n        Dog d = new Dog();\n        d.|\n    }\n}\n");
        require(result && result->path.size() >= 4, "expected a deep path");
        require(dynamic_cast<const ast::nodes::statements::ProgramNode*>(result->path.front()) != nullptr,
            "the path should start at the ProgramNode");
        for (std::size_t i = 0; i + 1 < result->path.size(); ++i) {
            const auto* next = result->path[i + 1];
            require(forEachChild(result->path[i], [next](const ast::ASTNode* c) { return c == next; }),
                "path link " + std::to_string(i) + " is not a parent/child pair");
        }
    });

    harness.addTest("MYT-427 the placeholder is anchored on the caret's line", []() {
        const std::string marked = std::string(kDogClass)
            + "function main(): void {\n    Dog d = new Dog();\n    d.|\n}\n";
        auto result = parseMarked(marked);
        require(result && result->placeholder(), "expected a placeholder");
        require(result->placeholder()->getLocation().getLine() == withCaret(marked).caret.line + 1,
            "the placeholder's 1-based line should be the caret line + 1");
    });

    harness.addTest("MYT-427 a caret past the end of a CRLF line lands before the \\r", []() {
        const std::string text =
            "class Dog {\r\n    public function bark(): void {}\r\n}\r\n"
            "function main(): void {\r\n    Dog d = new Dog();\r\n    d.\r\n}\r\n";
        auto result = analysis::parseForCompletion(text, 5, 99);
        require(result && dynamic_cast<const ast::nodes::classes::MemberAccessNode*>(result->placeholder()),
            "a clamped caret should still complete `d.`");
    });
}

void registerSideEffectTests(LspTestHarness& harness) {
    harness.addTest("MYT-427 a completion parse leaves the source cache as it was", []() {
        const std::string uri = "file:///test/cache_unchanged.mt";
        const std::string marked = std::string(kDogClass)
            + "function main(): void {\n    Dog d = new Dog();\n    d.|\n}\n";
        const auto source = withCaret(marked);
        auto docMgr = makeDocManager(uri, source.text);
        const auto before = cachedLines(uri);
        require(!before.empty(), "the open document should be in the source cache");

        require(analysis::parseForCompletion(source.text, source.caret.line, source.caret.character).has_value(),
            "a successful completion parse");
        require(!analysis::parseForCompletion("function main(): void {\n    Dog \n}\n", 1, 8).has_value(),
            "a failed completion parse");

        require(cachedLines(uri) == before, "the document's cached lines must not change");
        require(diagnostics::SourceFileCache::instance().getLineCount(analysis::kCompletionScratchPath) == 0,
            "the scratch path must be dropped from the cache");
    });
}

// The budgets leave room for less than one more parse of the document. A
// release build takes 3.1 to 3.4 parses for `p.` (two parses of the text with
// the placeholder, and the lookup), 5.4 to 6.0 for the unclosed call (four
// parses, some up to the caret, and a lexer run) and 1.6 to 1.8 for `extends`.
void registerLatencyTests(LspTestHarness& harness) {
    harness.addTest("MYT-427 completion on a 3,000-line document stays within the latency budget", []() {
        requireLatency("`p.`", largeFixture("    p.|"), 4.0);
        requireLatency("unclosed `foo(p.`", largeFixture("    foo(p.|"), 6.6);
    });

    // MYT-533 — `extends |` builds its environment from parseCurrentText
    // (LineBlanked: one whole-text parse plus the overlay), never contextAt.
    harness.addTest("MYT-533 extends on a 3,000-line broken document stays within the latency budget", []() {
        requireLatency("`extends `", largeFixture("    p.bark();") + "class B extends |", 2.2, "Dog");
    });
}

// MYT-428 — completionReceiverOf: what member completion lists the members
// of, read off the placeholder node. The receiver borrows the parse's AST,
// so both travel together.
struct ParsedReceiver {
    std::optional<CompletionParseResult> parse;
    std::optional<analysis::CompletionReceiver> receiver;

    const analysis::CompletionReceiver* operator->() const { return &*receiver; }
    explicit operator bool() const { return receiver.has_value(); }
};

ParsedReceiver receiverAt(const std::string& marked) {
    ParsedReceiver out;
    out.parse = parseMarked(marked);
    require(out.parse.has_value(), "the fixture should parse with the placeholder");
    out.receiver = analysis::completionReceiverOf(out.parse->placeholder());
    return out;
}

std::string inMain(const std::string& body) {
    return std::string(kDogClass) + "function main(): void {\n    Dog d = new Dog();\n    " + body + "\n}\n";
}

void registerReceiverTests(LspTestHarness& harness) {
    using Kind = analysis::CompletionReceiver::Kind;

    harness.addTest("MYT-428 `d.` is an expression receiver: the variable d", []() {
        auto receiver = receiverAt(inMain("d.|"));
        require(receiver && receiver->kind == Kind::Expression && !receiver->isStatic, "expected an expression");
        const auto* object = dynamic_cast<const ast::nodes::expressions::VariableNode*>(receiver->expression);
        require(object && object->getName() == "d", "the receiver should be `d`");
    });

    harness.addTest("MYT-428 `f().` is an expression receiver: the call", []() {
        auto receiver = receiverAt(inMain("f().|"));
        require(receiver && receiver->kind == Kind::Expression, "expected an expression");
        require(dynamic_cast<const ast::nodes::functions::FunctionCallNode*>(receiver->expression) != nullptr,
            "the receiver should be the call f()");
    });

    harness.addTest("MYT-428 `d.ba|` and `d.|(...)` keep d as the receiver", []() {
        auto prefixed = receiverAt(inMain("d.ba|"));
        require(prefixed && prefixed->kind == Kind::Expression
                && dynamic_cast<const ast::nodes::expressions::VariableNode*>(prefixed->expression),
            "a typed prefix still has d as the receiver");
        auto called = receiverAt(inMain("d.|();"));
        require(called && called->kind == Kind::Expression
                && dynamic_cast<const ast::nodes::expressions::VariableNode*>(called->expression),
            "a placeholder method call still has d as the receiver");
    });

    harness.addTest("MYT-428 `App::` and `App::cr|` are static-class receivers", []() {
        auto bare = receiverAt(inMain("App::|"));
        require(bare && bare->kind == Kind::StaticClass && bare->className == "App" && bare->isStatic,
            "App:: lists App's statics");
        auto prefixed = receiverAt(inMain("App::cr|"));
        require(prefixed && prefixed->kind == Kind::StaticClass && prefixed->className == "App",
            "App::cr keeps App as the class");
        auto called = receiverAt(inMain("App::|();"));
        require(called && called->kind == Kind::StaticClass && called->className == "App",
            "App::P() is a FunctionCallNode named \"App::P\"; still App");
    });

    harness.addTest("MYT-428 `super.` and `super.|()` are super receivers", []() {
        const std::string animal = "class Animal {\n    public function speak(): void {}\n}\n"
            "class Dog2 extends Animal {\n    public function bark(): void {\n        ";
        auto member = receiverAt(animal + "super.|\n    }\n}\n");
        require(member && member->kind == Kind::Super, "super. is a super receiver");
        auto call = receiverAt(animal + "super.|();\n    }\n}\n");
        require(call && call->kind == Kind::Super, "super.P() is a super receiver too");
    });

    harness.addTest("MYT-428 a bare name or a call argument is not a member position", []() {
        require(!receiverAt(inMain("x|")), "a bare identifier has no receiver");
        require(!receiverAt(inMain("foo(|")), "a call argument has no receiver");
    });
}

} // namespace

void CompletionParseTestSuite::registerTests(LspTestHarness& harness) {
    // === VARIANTS ===
    registerVariantTests(harness);
    // === NO PLACEHOLDER ===
    registerNoPlaceholderTests(harness);
    // === PATH ===
    registerPathTests(harness);
    // === SIDE EFFECTS ===
    registerSideEffectTests(harness);
    // === LATENCY ===
    registerLatencyTests(harness);
    registerCurrentTextTests(harness);
    // === RECEIVERS (MYT-428) ===
    registerReceiverTests(harness);
}

} // namespace mtype::lsp::test
