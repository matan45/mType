// MYT-556 / MYT-557 — completion on the discovery and array reflection API,
// registered into CompletionHandlerTestSuite: Library's statics and members,
// the Class members that lead to a Library, and Array's statics. The
// documents resolve lib/reflect from the fixture tree.

#include "CompletionHandlerTestSuite.hpp"

#include "../src/utils/LSPTypes.hpp"
#include "CompletionTestHelpers.hpp"

#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

const std::string kReflect =
    "import * from \"../../lib/reflect/Array.mt\";\n"
    "class Point {\n"
    "    public int x;\n"
    "}\n";

void requireAll(const std::vector<CompletionItem>& items, const std::vector<const char*>& names,
                const std::string& where) {
    for (const char* name : names) {
        require(hasItemWithLabel(items, name), where + " should offer " + name + "()");
    }
}

} // namespace

void registerMyt556CompletionTests(LspTestHarness& harness) {

    harness.addTest("MYT-556 Library:: offers getLoaded and findClassesWithAnnotation", []() {
        auto items = completeAgainstStdlibMarked(kReflect + "Library::|getLoaded();\n");
        requireAll(items, {"getLoaded", "findClassesWithAnnotation", "load", "unload"}, "Library::");
    });

    harness.addTest("MYT-556 a Library offers its classes and interfaces", []() {
        auto items = completeAgainstStdlibMarked(kReflect + "Library main = Library::getLoaded()[0];\n"
                                                            "main.|getName();\n");
        requireAll(items, {"getName", "isMainProgram", "getClasses", "getInterfaces", "getClassesWithAnnotation"},
                   "a Library");
    });

    harness.addTest("MYT-556 a Class offers getLibrary and getSourceFile", []() {
        auto items = completeAgainstStdlibMarked(kReflect + "Class::forName(\"Point\").|getName();\n");
        requireAll(items, {"getLibrary", "getSourceFile"}, "Class::forName(\"Point\").");
    });

    harness.addTest("MYT-557 Array:: offers newInstance, getLength, get and set", []() {
        auto items = completeAgainstStdlibMarked(kReflect + "Array::|getLength(null);\n");
        requireAll(items, {"newInstance", "getLength", "get", "set"}, "Array::");
    });
}

} // namespace mtype::lsp::test
