#include "LibraryTestSuite.hpp"
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <string>
#include <vector>
#include "../testFramework/TempProjects.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"

// MYT-745: the compiler refuses the accesses it can see. A program built
// against a library whose newer version hides a field is refused when it runs,
// by both tiers and by the class that declares the field.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;

    namespace
    {
        std::string cellSource(const std::string& a, const std::string& b)
        {
            return "class Cell {\n  " + a + " int a = 1;\n  " + b + " int b = 2;\n  public constructor() {}\n"
                   "  public function own(): int { this.a = this.a + 0; return this.a * 10 + this.b; }\n}\n";
        }

        const std::string kUserSource =
            "import lib \"CellLib\";\n"
            "class Mine extends Cell {\n  public constructor() : super() {}\n"
            "  public function readA(): int { return this.a; }\n"
            "  public function readB(): int { return this.b; }\n"
            "  public function writeA(): int { this.a = 5; return 5; }\n"
            "  public function writeB(): int { this.b = 6; return this.b; }\n}\n"
            "class App {\n"
            "  public static function readA(Cell c): int { return c.a; }\n"
            "  public static function readB(Cell c): int { return c.b; }\n"
            "  public static function writeA(Cell c): int { c.a = 7; return 7; }\n"
            "  public static function writeB(Cell c): int { c.b = 8; return 8; }\n"
            "  public static function ask(int what, Cell c, Mine m): int {\n"
            "    if (what == 0) { return c.own(); }\n"
            "    if (what == 1) { return App::readA(c); }\n    if (what == 2) { return App::readB(c); }\n"
            "    if (what == 3) { return App::writeA(c); }\n    if (what == 4) { return App::writeB(c); }\n"
            "    if (what == 5) { return m.readA(); }\n    if (what == 6) { return m.readB(); }\n"
            "    if (what == 7) { return m.writeA(); }\n    return m.writeB();\n  }\n"
            // Often enough for the JIT.
            "  public static function many(int what): int {\n"
            "    Cell c = new Cell();\n    Mine m = new Mine();\n    int got = 0;\n"
            "    for (int i = 0; i < 700; i++) { got = App::ask(what, c, m); }\n    return got;\n  }\n}\n";

        // What App::many answers, or the error.
        std::string ask(ScriptInterpreter& interp, int64_t what)
        {
            try
            {
                return std::to_string(value::asInt(interp.callStaticMethod("App", "many", {value::Value(what)})));
            }
            catch (const std::exception& e)
            {
                return std::string("refused: ") + e.what();
            }
        }

        void checkHiddenFields(ScriptInterpreter& interp)
        {
            TempProjects projects("hidden_fields");
            projects.library("CellLib", cellSource("public", "public"));
            const auto newer = projects.library("CellLib", cellSource("private", "protected"), "newer");
            loadWithLibraries(interp, projects.program(kUserSource, "CellLib"), {newer});
            const std::string privateField = "Cannot access private field 'a' of class 'Cell' from class ";
            const std::string protectedField = "Cannot access protected field 'b' of class 'Cell' from class ";
            const std::vector<std::string> expected = {
                "12",                                             // the class itself
                privateField + "'App'", protectedField + "'App'",  // a class outside
                privateField + "'App'", protectedField + "'App'",
                privateField + "'Mine'", "2",                      // a subclass
                privateField + "'Mine'", "6",
            };
            for (size_t what = 0; what < expected.size(); ++what)
            {
                const std::string got = ask(interp, static_cast<int64_t>(what));
                const bool shouldRefuse = expected[what].starts_with("Cannot access");
                const bool matches = shouldRefuse
                    ? got.starts_with("refused: ") && got.find(expected[what]) != std::string::npos
                    : got == expected[what];
                if (!matches)
                {
                    throw std::runtime_error("access " + std::to_string(what) + ": expected '" + expected[what] +
                                             "', got '" + got + "'");
                }
            }
        }
    }

    void LibraryTestSuite::setupFieldAccessTests()
    {
        addInterpreterCallbackTest("MYT-745 Fields a newer library hides", "", checkHiddenFields);
    }
}
