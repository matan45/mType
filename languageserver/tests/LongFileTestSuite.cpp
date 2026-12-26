#include "LongFileTestSuite.hpp"
#include "../src/handlers/CodeActionHandler.hpp"
#include "../src/handlers/CodeLensHandler.hpp"
#include "../src/handlers/HoverHandler.hpp"
#include "../src/handlers/ReferencesHandler.hpp"
#include "../src/handlers/RenameHandler.hpp"
#include "../src/handlers/SemanticTokensHandler.hpp"
#include "NavigationFixture.hpp"

#include <chrono>
#include <cstddef>
#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

constexpr std::size_t kClasses = 600;

// Behind each use of a name of the first lines stands that name in a comment.
std::string longText() {
    std::string text =
        "int limit/*limit*/ = 5;\n"
        "class Kit/*Kit*/ {\n"
        "    public static int total/*total*/ = 0;\n"
        "    public int size/*size*/ = 1;\n"
        "    public static function next/*next*/(int step): int { return step; }\n"
        "    public function get/*get*/(): int { return this.size/*size*/; }\n"
        "}\n";
    for (std::size_t i = 0; i < kClasses; ++i) {
        const std::string n = std::to_string(i);
        text += "class Part" + n + " {\n"
            "    private int size = 1;\n"
            "    public constructor(int size) {}\n"
            "    public function get(Kit/*Kit*/ k): int { return Kit/*Kit*/::total/*total*/ + k.get/*get*/() + size; }\n"
            "    public function next(int step): int { return size + step; }\n"
            "}\n"
            "function use" + n + "(Kit/*Kit*/ k, int step): int {\n"
            "    int sum = Kit/*Kit*/::next/*next*/(step) + k.get/*get*/() + limit/*limit*/;\n"
            "    sum = sum + k.size/*size*/ + Kit/*Kit*/::total/*total*/;\n"
            "    return sum;\n"
            "}\n";
    }
    return text;
}

const std::vector<std::string> kNames = {"limit", "Kit", "total", "size", "next", "get"};

std::size_t countOf(const std::string& text, const std::string& word) {
    std::size_t count = 0;
    for (std::size_t at = text.find(word); at != std::string::npos; at = text.find(word, at + 1)) ++count;
    return count;
}

// A long file that is open, and a clock that starts when it is.
class LongFile {
public:
    LongFile() {
        fixture.write("Long.mt", text);
        uri = fixture.open("Long.mt");
        start_ = std::chrono::steady_clock::now();
    }

    // Where the name is declared.
    Position declarationOf(const std::string& name) const { return positionOf(text.find(name + "/*")); }
    Position lastPlaceOf(const std::string& written) const { return positionOf(text.rfind(written)); }
    std::size_t usesOf(const std::string& name) const { return countOf(text, name + "/*" + name + "*/"); }

    // Well below the limit on a slow machine; with a look at the file for each
    // use far above it on a fast one.
    void requireFast() const {
        const auto taken = std::chrono::steady_clock::now() - start_;
        require(taken < std::chrono::seconds(5), "took "
            + std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(taken).count()) + " ms");
    }

    const std::string text = longText();
    NavigationFixture fixture;
    std::string uri;

private:
    Position positionOf(std::size_t offset) const {
        return fixture.docMgr.getDocument(uri)->tokenOffsets->positionOf(offset);
    }

    std::chrono::steady_clock::time_point start_;
};

void requireRenamed(LongFile& file, const std::string& name, const std::string& newName) {
    const auto result = RenameHandler(&file.fixture.docMgr, file.fixture.index)
                            .rename(file.uri, file.declarationOf(name), newName);
    require(result.ok, "the rename of " + name + " failed: " + result.error);
    const std::size_t found = result.edit.changes.at(file.uri).size();
    require(found == file.usesOf(name), name + ": " + std::to_string(found) + " edits, not "
        + std::to_string(file.usesOf(name)));
}

} // namespace

void LongFileTestSuite::registerTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 references in a long file take no time per use and line", []() {
        LongFile file;
        ReferencesHandler handler(&file.fixture.docMgr, file.fixture.index);
        for (const auto& name : kNames) {
            const std::size_t found = handler.handleReferences(file.uri, file.declarationOf(name), true).size();
            require(found == file.usesOf(name), name + ": " + std::to_string(found) + " references, not "
                + std::to_string(file.usesOf(name)));
        }
        file.requireFast();
    });

    harness.addTest("MYT-756 a rename in a long file takes no time per use and line", []() {
        LongFile file;
        for (const auto& name : kNames) requireRenamed(file, name, name == "Kit" ? "Box" : "other");
        file.requireFast();
    });

    harness.addTest("MYT-756 a new name with many uses elsewhere takes no time per use and line", []() {
        LongFile file;
        requireRenamed(file, "total", "sum");
        requireRenamed(file, "get", "use1");
        requireRenamed(file, "size", "step");
        file.requireFast();
    });

    harness.addTest("MYT-756 the tokens and lenses of a long file take no time per class and line", []() {
        LongFile file;
        const auto tokens = SemanticTokensHandler(&file.fixture.docMgr).handleSemanticTokensFull(file.uri);
        require(tokens.data.size() / 5 > 20 * kClasses, "got " + std::to_string(tokens.data.size() / 5) + " tokens");
        const auto lenses = CodeLensHandler(&file.fixture.docMgr).handleCodeLens(file.uri);
        require(lenses.size() == 1 && lenses.front().command, "expected a lens for Kit");
        require(lenses.front().command->title == std::to_string(file.usesOf("Kit") - 1) + " references",
                "got " + lenses.front().command->title);
        file.requireFast();
    });

    harness.addTest("MYT-756 hover and code actions in a long file take no time per class, use and line", []() {
        LongFile file;
        CodeActionHandler actions(&file.fixture.docMgr, file.fixture.index);
        HoverHandler hovers(&file.fixture.docMgr);
        const Position field = file.lastPlaceOf("size/*size*/");
        const Position lastClass = file.lastPlaceOf("private int size");
        for (int i = 0; i < 20; ++i) {
            const auto offered = actions.handleCodeAction(file.uri, Range{lastClass, lastClass}, {});
            require(!offered.empty(), "expected the actions of a class");
            const auto hover = hovers.handleHover(file.uri, field);
            require(hover && hover->contents.find("Kit::size : int") != std::string::npos, "expected the field");
        }
        file.requireFast();
    });
}

} // namespace mtype::lsp::test
