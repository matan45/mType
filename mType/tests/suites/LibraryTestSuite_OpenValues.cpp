#include "LibraryTestSuite.hpp"
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <string>
#include "../testFramework/TempProjects.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"

// MYT-752: what a call of a library's interface gives, when nothing says its
// type, is made the int it is needed as: in the program that calls it, and in
// the library itself.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;

    namespace
    {
        const std::string kLibrary =
            "import * from \"primitives/Int.mt\";\n"
            "interface Step<A, B> { function apply(A item): B; }\n"
            "interface Service { function <A, B> convert(A item, Step<A, B> step): B; }\n"
            "class Converts implements Service {\n  public constructor() { }\n"
            "  public function <A, B> convert(A item, Step<A, B> step): B { return step.apply(item); }\n}\n"
            "class Inside {\n"
            "  public static function next(Service service, Int number): int {\n"
            "    int plain = service.convert(number, x -> x);\n    return plain + 1;\n  }\n"
            "  public static function wrong(Service service): int { return service.convert(service, x -> x); }\n}\n";

        const std::string kApp =
            "import lib \"ServiceLib\";\nimport * from \"primitives/Int.mt\";\n"
            "class App {\n"
            "  public static function own(): int {\n    Service service = new Converts();\n"
            "    int[] squares = [0, 1, 4, 9];\n    return squares[service.convert(new Int(3), x -> x)];\n  }\n"
            "  public static function inside(): int { return Inside::next(new Converts(), new Int(4)); }\n"
            "  public static function wrong(): int { Service service = new Converts(); "
            "return service.convert(service, x -> x); }\n"
            "  public static function wrongInside(): int { return Inside::wrong(new Converts()); }\n}\n";

        void requireNumber(ScriptInterpreter& interp, const std::string& method, int64_t expected)
        {
            const value::Value got = interp.callStaticMethod("App", method, {});
            if (!value::isInt(got) || value::asInt(got) != expected)
            {
                throw std::runtime_error(method + ": expected the int " + std::to_string(expected));
            }
        }

        void requireCastError(ScriptInterpreter& interp, const std::string& method)
        {
            std::string got = "no error";
            try
            {
                interp.callStaticMethod("App", method, {});
            }
            catch (const std::exception& e)
            {
                got = e.what();
            }
            if (got.find("Cannot cast Converts to int") == std::string::npos)
            {
                throw std::runtime_error(method + ": expected a cast error, got '" + got + "'");
            }
        }

        void checkRuns(ScriptInterpreter& interp)
        {
            TempProjects projects("open_values");
            const auto library = projects.library("ServiceLib", kLibrary);
            loadWithLibraries(interp, projects.program(kApp, "ServiceLib"), {library});
            requireNumber(interp, "own", 9);
            requireNumber(interp, "inside", 5);
            requireCastError(interp, "wrong");
            requireCastError(interp, "wrongInside");
        }
    }

    void LibraryTestSuite::setupOpenValueTests()
    {
        addInterpreterCallbackTest("MYT-752 Open result of a library's generic method", "", checkRuns);
    }
}
