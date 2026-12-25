#include "LibraryTestSuite.hpp"

#include <filesystem>
#include <string>

#include "../testFramework/CommandLineProject.hpp"

// MYT-757: a script and a compiled program of a project have the packages that
// the project lists, as its executable has.
namespace tests::testSuite
{
    using namespace testFramework;
    namespace fs = std::filesystem;

    namespace
    {
        std::string projectText(const std::string& name, const std::string& version, const std::string& packages = "",
                                const std::string& searchPath = "")
        {
            return "<Project Name=\"" + name + "\" Version=\"" + version + "\">\n"
                   "  <Source><Include>src/*.mt</Include></Source>\n  <Output Directory=\"build\" />\n"
                   "  <Imports>" + (searchPath.empty() ? "" : "<SearchPath>" + searchPath + "</SearchPath>") + "</Imports>\n"
                   "  <Dependencies>" + packages + "</Dependencies>\n</Project>\n";
        }

        const std::string kBase = "class Basis {\n    public int b;\n    public constructor(int b) { this.b = b; }\n"
                                  "    public function twice(): int { return this.b * 2; }\n}\n";

        const std::string kKept = "class Kept {\n    public Class c; public Field f; public Method m; public Constructor k;\n"
                                  "    public Library lib;\n    public constructor() { }\n}\n"
                                  "function fill(Kept kept, string path): void {\n    Library::load(path);\n"
                                  "    kept.c = Class::forName(\"Basis\");\n    kept.f = kept.c.getField(\"b\");\n"
                                  "    kept.m = kept.c.getMethod(\"twice\", 0);\n    kept.k = kept.c.getConstructor(1);\n"
                                  "    kept.lib = Library::getLoaded()[1];\n    Library::unload(\"Basis\");\n}\n";

        std::string caught(const std::string& name, const std::string& use)
        {
            return "function " + name + "(Kept kept): string {\n    try { " + use + "; return \"no error\"; }\n"
                   "    catch (IllegalStateException e) { return e.getMessage(); }\n}\n"
                   "for (int i = 0; i < 200; i++) { " + name + "(kept); }\nprint(\"" + name + ": \" + " + name + "(kept));\n";
        }

        void checkKeptHandles()
        {
            const std::string imports = "import * from \"reflect/Class.mt\";\nimport * from \"reflect/Library.mt\";\n"
                                        "import * from \"exceptions/IllegalStateException.mt\";\n";
            const CommandLineProject projects("kept_handles", {
                {"basis/Basis.mtproj", projectText("Basis", "1.0.0")}, {"basis/src/Basis.mt", kBase},
                {"app/App.mtproj", projectText("App", "1.0.0", "", fs::absolute("mType/tests/testFiles/lib").generic_string())},
            });
            requireText(projects.mType("--build --lib", "basis/Basis.mtproj"), "Build succeeded", "mType --build --lib");
            projects.add("app/src/Main.mt", imports + kKept + "Kept kept = new Kept();\nfill(kept, \"" +
                             projects.path("basis/build/Basis.mtcLib").generic_string() + "\");\n" +
                             caught("className", "kept.c.getName()") + caught("fields", "kept.c.getFields()") +
                             caught("fieldType", "kept.f.getType()") + caught("method", "kept.m.getParameters()") +
                             caught("create", "kept.k.newInstance(new Object[1])") + "print(\"end\");\n");
            requireText(projects.mType("--compile", "app/src/Main.mt"), "Successfully compiled", "mType --compile");
            const std::string stale = ": Stale reflection handle: its class was unloaded\n";
            for (const std::string file : {"app/src/Main.mt", "app/src/Main.mtc"})
            {
                for (const std::string tier : {"--no-jit", "--jit-threshold=2 --osr-threshold=3"})
                {
                    requireText(projects.mType(tier, file),
                                "className" + stale + "fields" + stale + "fieldType" + stale + "method" + stale +
                                    "create" + stale + "end\n",
                                "mType " + tier + " " + file);
                }
            }
        }
    }

    void LibraryTestSuite::setupPackageTests()
    {
        const auto add = [this](const std::string& name, void (*check)()) {
            addCallbackTest("MYT-757 " + name, "", [check](services::ScriptAPI&) { check(); });
        };
        add("A reflection object of an unloaded library raises IllegalStateException", checkKeptHandles);
    }
}
