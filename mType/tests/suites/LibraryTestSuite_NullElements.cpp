#include "LibraryTestSuite.hpp"
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <string>
#include "../testFramework/TempProjects.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"

// MYT-749: the `?` of an `Item?[]` is recorded in a library, so a program
// built against it is held to it, and so is the check of an unset element.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;

    namespace
    {
        const std::string kLibrary =
            "class Item {\n  public int n;\n  public constructor(int n) { this.n = n; }\n}\n"
            "class Shelf {\n  public Item?[] gaps = new Item?[2];\n  public Item[] items = new Item[2];\n"
            "  public constructor() { this.gaps[1] = new Item(4); this.items[1] = new Item(5); }\n"
            "  public function all(): Item?[] { return this.gaps; }\n"
            "  public function first(): Item { return this.items[0]; }\n"
            "  public static function sum(Item?[] items): int {\n    int sum = 0;\n"
            "    for (Item? item : items) { if (item != null) { sum += item.n; } }\n    return sum;\n  }\n}\n";

        const std::string kApp =
            "import lib \"ShelfLib\";\n"
            "class App {\n"
            "  public static function gaps(): int { return Shelf::sum(new Shelf().all()); }\n"
            "  public static function items(): int { return Shelf::sum(new Shelf().items); }\n"
            "  public static function second(): int { Item item = new Shelf().items[1]; return item.n; }\n"
            "  public static function unset(): int { Item item = new Shelf().items[0]; return item.n; }\n"
            "  public static function unsetInside(): int { return new Shelf().first().n; }\n}\n";

        void requireSum(ScriptInterpreter& interp, const std::string& method, int64_t expected)
        {
            const int64_t got = value::asInt(interp.callStaticMethod("App", method, {}));
            if (got != expected)
            {
                throw std::runtime_error(method + ": expected " + std::to_string(expected) + ", got " +
                                         std::to_string(got));
            }
        }

        void requireError(const std::string& what, const std::string& expected, const auto& run)
        {
            std::string got = "no error";
            try
            {
                run();
            }
            catch (const std::exception& e)
            {
                got = e.what();
            }
            if (got.find(expected) == std::string::npos)
            {
                throw std::runtime_error(what + ": expected '" + expected + "', got '" + got + "'");
            }
        }

        void checkRuns(ScriptInterpreter& interp)
        {
            TempProjects projects("null_elements");
            const auto library = projects.library("ShelfLib", kLibrary);
            loadWithLibraries(interp, projects.program(kApp, "ShelfLib"), {library});
            requireSum(interp, "gaps", 4);
            requireSum(interp, "items", 5);
            requireSum(interp, "second", 5);
            const std::string unset = "Element 0 of the 'Item[]' was never set";
            requireError("unset", unset, [&] { interp.callStaticMethod("App", "unset", {}); });
            requireError("unsetInside", unset, [&] { interp.callStaticMethod("App", "unsetInside", {}); });
        }

        void checkCompiles(ScriptInterpreter&)
        {
            TempProjects projects("null_elements_errors");
            projects.library("ShelfLib", kLibrary);
            const auto refused = [&](const std::string& statement, const std::string& expected) {
                requireError(statement, expected, [&] {
                    projects.program("import lib \"ShelfLib\";\nShelf shelf = new Shelf();\n" + statement + "\n",
                                     "ShelfLib");
                });
            };
            refused("Item[] all = shelf.all();", "Cannot assign 'Item?[]' to 'Item[]': its elements may be null");
            refused("Item item = shelf.gaps[1];", "Cannot assign nullable value to non-nullable type 'Item'");
            refused("print(shelf.all()[1].n);", "nullable receiver");
            refused("shelf.items[0] = null;", "Cannot assign null to non-nullable type 'Item'");
        }
    }

    void LibraryTestSuite::setupNullElementTests()
    {
        addInterpreterCallbackTest("MYT-749 Null elements of a library's arrays", "", checkRuns);
        addInterpreterCallbackTest("MYT-749 Null elements of a library's arrays, refused", "", checkCompiles);
    }
}
