#include "LibraryTestSuite.hpp"
#include <cstdint>
#include <stdexcept>
#include <string>
#include "../testFramework/TempProjects.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"

// MYT-742: a string switch with 300 cases and the equality of a class with 300
// fields, compiled into a library and used by another program. Both were one
// instruction with more operands than the format holds.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;

    namespace
    {
        std::string largeLibrary()
        {
            std::string source = "public class Row {\n";
            for (int i = 0; i < 300; ++i) source += "  public int f" + std::to_string(i) + ";\n";
            source += "}\npublic class Keys {\n  public static function pick(string key): int {\n    switch (key) {\n";
            for (int i = 0; i < 300; ++i)
                source += "      case \"k" + std::to_string(i) + "\": return " + std::to_string(i) + ";\n";
            return source + "    }\n    return -1;\n  }\n}\n";
        }

        const std::string kApp = R"(
class Wide extends Row { public int extra; }
class App {
  public static function equalRows(int n): int {
    int equal = 0;
    for (int i = 0; i < n; i++) {
      Row a = new Row();
      Row b = new Row();
      a.f299 = i % 3;
      b.f299 = i % 2;
      if (a.equals(b)) { equal++; }
      if (a.hashCode() == b.hashCode()) { equal = equal + 1000; }
    }
    return equal;
  }
  public static function equalSubclassRows(int n): int {
    int equal = 0;
    for (int i = 0; i < n; i++) {
      Wide a = new Wide();
      Wide b = new Wide();
      a.f298 = i % 3;
      b.f298 = i % 2;
      b.extra = i % 4 / 3;
      if (a.equals(b)) { equal++; }
    }
    return equal;
  }
  public static function picked(int n): int {
    int sum = 0;
    for (int i = 0; i < n; i++) { sum = sum + Keys::pick("k" + (i % 301)); }
    return sum;
  }
})";

        void requireCall(ScriptInterpreter& interp, const std::string& method, int64_t expected)
        {
            const value::Value result = interp.callStaticMethod("App", method, {value::Value(int64_t{600})});
            const std::string got = value::isInt(result) ? std::to_string(value::asInt(result)) : "no int";
            if (got != std::to_string(expected))
                throw std::runtime_error("App." + method + ": expected " + std::to_string(expected) + ", got " + got);
        }
    }

    void LibraryTestSuite::setupLargeDeclarationTests()
    {
        addInterpreterCallbackTest("MYT-742 A Library With A Large Switch And A Class With Many Fields", "",
            [](ScriptInterpreter& interp)
            {
                TempProjects projects("large");
                const auto library = projects.library("LargeLib", largeLibrary());
                loadWithLibraries(interp, projects.program(kApp, "LargeLib"), {library});
                requireCall(interp, "equalRows", 200 * 1001);  // i % 6 is 0 or 1
                requireCall(interp, "equalSubclassRows", 150);  // of those, i % 4 is not 3
                requireCall(interp, "picked", 299 * 300 / 2 - 1 + 298 * 299 / 2);
            });
    }
}
