// MYT-555 — member completion on reflection values, registered into
// CompletionHandlerTestSuite: after Class::forName("X"). and obj.getClass().
// (complete source and mid-edit), and on the Method and Field mirrors they
// lead to. The documents resolve lib/reflect from the fixture tree.

#include "CompletionHandlerTestSuite.hpp"

#include "../src/utils/LSPTypes.hpp"
#include "CompletionTestHelpers.hpp"

#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

const std::string kPoint =
    "import * from \"../../lib/reflect/Class.mt\";\n"
    "class Point {\n"
    "    public int x;\n"
    "    public function move(int by): int { return by; }\n"
    "}\n"
    "Point p = new Point();\n";

void requireAll(const std::vector<CompletionItem>& items, const std::vector<const char*>& names,
                const std::string& where) {
    for (const char* name : names) {
        require(hasItemWithLabel(items, name), where + " should offer " + name + "()");
    }
}

} // namespace

void registerMyt555CompletionTests(LspTestHarness& harness) {

    harness.addTest("MYT-555 Class::forName(\"Point\"). offers Class members", []() {
        auto items = completeAgainstStdlibMarked(kPoint + "Class::forName(\"Point\").|getName();\n");
        requireAll(items, {"getName", "getMethods", "getField", "isArray", "getAnnotations"},
                   "Class::forName(\"Point\").");
        require(!hasItemWithLabel(items, "class"), "a member list should not offer the keyword class");
    });

    harness.addTest("MYT-555 Class::forName(\"Point\"). mid-edit offers Class members", []() {
        auto items = completeAgainstStdlibAfterEdit(kPoint + "Class::forName(\"Point\").getName();\n",
                                                    kPoint + "Class::forName(\"Point\").|\n");
        requireAll(items, {"getName", "getMethods", "isInterface"}, "Class::forName(\"Point\"). mid-edit");
        require(!hasItemWithLabel(items, "class"), "a member list should not offer the keyword class");
    });

    harness.addTest("MYT-555 obj.getClass(). mid-edit offers Class members", []() {
        auto items = completeAgainstStdlibAfterEdit(kPoint + "p.getClass().getName();\n",
                                                    kPoint + "p.getClass().|\n");
        requireAll(items, {"getName", "getSuperclass", "getDeclaredAnnotations"}, "p.getClass(). mid-edit");
    });

    harness.addTest("MYT-555 a Method mirror offers invoke and getParameters", []() {
        auto items = completeAgainstStdlibMarked(
            kPoint + "Class::forName(\"Point\").getMethod(\"move\", 1).|getName();\n");
        requireAll(items, {"invoke", "getParameters", "getReturnType", "getAnnotations"}, "a Method mirror");
    });

    harness.addTest("MYT-555 a Field mirror offers get, set and getAnnotations", []() {
        auto items = completeAgainstStdlibMarked(
            kPoint + "Class::forName(\"Point\").getField(\"x\").|getName();\n");
        requireAll(items, {"get", "set", "getAnnotations", "getType"}, "a Field mirror");
        require(!hasItemWithLabel(items, "getNativeHandle"), "MYT-555 removed getNativeHandle()");
    });
}

} // namespace mtype::lsp::test
