#include "ExeTestSuite.hpp"

#include "../testFramework/CommandLineProject.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

// MYT-743: a built program reports an error as a script does: the diagnostic
// with the place in its own source files (they are compiled from one temporary
// file, whose name appeared) and the calls that led there.
namespace tests::testSuite
{
    namespace
    {
        using namespace testFramework;

        std::string projectText(const std::string& name, const std::string& dependencies = "")
        {
            return "<Project Name=\"" + name + "\" Version=\"1.0.0\">\n"
                   "<Source><Include>src/*.mt</Include></Source>\n<Output Directory=\"build\" />\n" +
                   dependencies + "</Project>\n";
        }

        const std::string kLibrary = "class Shares {\n"
                                     "    public static function each(int all, int people): int {\n"
                                     "        return all / people;\n"
                                     "    }\n"
                                     "}\n";
        const std::string kCount = "class Count {\n"
                                   "    public static function people(): int { return 0; }\n"
                                   "}\n";

        void requireReport(const std::string& output, const std::string& place,
                           const std::vector<std::string>& calls)
        {
            requireText(output, "started", "the program");
            requireText(output, "error[MT-E5005]: Division by zero", "the program");
            requireText(output, place, "the program");
            for (const auto& call : calls) requireText(output, call, "the program");
            requireNoText(output, "_mtype_bundle_", "the program");
            requireNoText(output, "|", "the program");  // no snippet: the program has no sources
        }

        void checkErrorOfOneProgram()
        {
            const CommandLineProject project("exe_error", {
                {"app.mtproj", projectText("app")},
                {"src/Count.mt", kCount},
                {"src/Main.mt", "@EntryPoint\nclass Main {\n"
                                "    public static function share(int all): int { return all / Count::people(); }\n"
                                "    public static function main(string[] args): void {\n"
                                "        print(\"started\");\n"
                                "        print(Main::share(8));\n    }\n}\n"}});
            requireText(project.mType("--build --exe", "app.mtproj"), "Build succeeded", "mType --build --exe");
            requireReport(project.runBuilt("build/app"), "Main.mt:3:", {"at Main::share/int$static (", "Main.mt:6:",
                                                                         "at Main::main/string[]$static (native code)"});
        }

        // After its first wait nobody is below main any more: the report names
        // main alone.
        void checkErrorOfAnAsyncMain()
        {
            const CommandLineProject project("exe_async_error", {
                {"app.mtproj", projectText("app")},
                {"src/Main.mt", "@EntryPoint\nclass Main {\n"
                                "    public static function async main(string[] args): Promise<void> {\n"
                                "        print(\"started\");\n"
                                "        await delay(1);\n"
                                "        print(8 / args.length);\n    }\n}\n"}});
            requireText(project.mType("--build --exe", "app.mtproj"), "Build succeeded", "mType --build --exe");
            requireReport(project.runBuilt("build/app"), "Main.mt:6:", {});
        }

        void checkErrorInALibrary()
        {
            const CommandLineProject project("exe_library_error", {
                {"lib/Shares.mtproj", projectText("Shares")},
                {"lib/src/Shares.mt", kLibrary},
                {"app.mtproj", projectText("app", "<Dependencies><Package Name=\"Shares\" Version=\"1.0.0\" />"
                                                  "</Dependencies>\n")},
                {"src/Main.mt", "import lib \"Shares\";\n@EntryPoint\nclass Main {\n"
                                "    public static function main(string[] args): void {\n"
                                "        print(\"started\");\n"
                                "        print(Shares::each(8, 0));\n    }\n}\n"}});
            requireText(project.mType("--build --lib", "lib/Shares.mtproj"), "Build succeeded", "mType --build --lib");
            std::filesystem::create_directories(project.path("libs"));
            std::filesystem::copy_file(project.path("lib/build/Shares.mtcLib"), project.path("libs/Shares.mtcLib"));
            requireText(project.mType("--build --exe", "app.mtproj"), "Build succeeded", "mType --build --exe");
            requireReport(project.runBuilt("build/app"), "Shares.mt:3:",
                          {"at Shares::each/int,int$static (", "Main.mt:6:"});
        }

        // Follow-up of MYT-698: what caused the exception, from the source,
        // from a .mtc and from a library that an executable uses.
        void checkCauses()
        {
            std::ifstream exception("mType/tests/testFiles/lib/exceptions/Exception.mt");
            const CommandLineProject project("exe_causes", {
                {"lib/Store.mtproj", projectText("Store")},
                {"lib/src/Exception.mt", std::string(std::istreambuf_iterator<char>(exception), {})},
                {"lib/src/Store.mt", "import * from \"./Exception.mt\";\nclass Store {\n"
                                     "    static function write(): void { throw new Exception(\"disk full\"); }\n"
                                     "    public static function save(): void {\n"
                                     "        try { Store::write(); }\n"
                                     "        catch (Exception e) { throw new Exception(\"not saved\", e); }\n    }\n}\n"},
                {"script.mt", "import * from \"./lib/src/Store.mt\";\nStore::save();\n"},
                {"app.mtproj", projectText("app", "<Dependencies><Package Name=\"Store\" Version=\"1.0.0\" />"
                                                  "</Dependencies>\n")},
                {"src/Main.mt", "import lib \"Store\";\n@EntryPoint\nclass Main {\n"
                                "    public static function main(string[] args): void { Store::save(); }\n}\n"}});
            const auto check = [](const std::string& output, const std::string& command) {
                requireText(output, "uncaught exception of type 'Exception': not saved", command);
                requireText(output, "  caused by Exception: disk full (thrown at ", command);
                requireText(output, "Store.mt:3:37)", command);
            };
            check(project.mType("", "script.mt"), "mType script.mt");
            requireText(project.mType("--compile", "script.mt"), "Successfully compiled", "mType --compile");
            check(project.mType("", "script.mtc"), "mType script.mtc");

            requireText(project.mType("--build --lib", "lib/Store.mtproj"), "Build succeeded", "mType --build --lib");
            std::filesystem::create_directories(project.path("libs"));
            std::filesystem::copy_file(project.path("lib/build/Store.mtcLib"), project.path("libs/Store.mtcLib"));
            requireText(project.mType("--build --exe", "app.mtproj"), "Build succeeded", "mType --build --exe");
            check(project.runBuilt("build/app"), "the program");
        }

        void checkMainBesideAnotherMain()
        {
            const CommandLineProject project("exe_two_mains", {
                {"app.mtproj", projectText("app")},
                {"src/Main.mt", "@EntryPoint\nclass Main {\n"
                                "    public static function main(int n): void { print(\"number\"); }\n"
                                "    public static function main(string[] args): void { print(\"arguments\"); }\n}\n"}});
            requireText(project.mType("--build --exe", "app.mtproj"), "Build succeeded", "mType --build --exe");
            requireText(project.runBuilt("build/app"), "arguments", "the program");
        }
    }

    void ExeTestSuite::addErrorReportTests()
    {
        addCallbackTest("Exe - Uncaught Error Names The Source File (MYT-743)", "", [](auto&) { checkErrorOfOneProgram(); });
        addCallbackTest("Exe - Uncaught Error Of An Async main (MYT-699)", "", [](auto&) { checkErrorOfAnAsyncMain(); });
        addCallbackTest("Exe - Uncaught Error In A Library (MYT-743)", "", [](auto&) { checkErrorInALibrary(); });
        addCallbackTest("Exe - Causes Of An Uncaught Exception (MYT-698)", "", [](auto&) { checkCauses(); });
        addCallbackTest("Exe - main Beside Another main (MYT-750)", "", [](auto&) { checkMainBesideAnotherMain(); });
    }
}
