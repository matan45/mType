#include "ExeTestSuite.hpp"

#include "../testFramework/CommandLineProject.hpp"

#include <filesystem>
#include <stdexcept>
#include <string>

// MYT-739: mType runs a .mtc file as it runs its source, whatever other
// options are given. It was read as a script: "Unexpected character".
namespace tests::testSuite
{
    namespace
    {
        using namespace testFramework;

        // The loop is hot, so compiled code runs too.
        const std::string kSum = "class Sum {\n"
                                 "    public static function upTo(int n): int {\n"
                                 "        int all = 0;\n"
                                 "        for (int i = 1; i <= n; i++) { all += i; }\n"
                                 "        return all;\n    }\n}\n";
        const std::string kMain = "import * from \"./Sum.mt\";\n"
                                  "int last = 0;\n"
                                  "for (int i = 0; i < 3000; i++) { last = Sum::upTo(i % 100); }\n"
                                  "print(\"last: \" + last);\n";
        const std::string kPrinted = "last: 4950";

        void requireSame(const std::string& expected, const std::string& actual, const std::string& command)
        {
            if (expected == actual) return;
            throw std::runtime_error(command + " printed:\n" + actual + "\nand the source:\n" + expected);
        }

        CommandLineProject compiledProject(const std::string& name)
        {
            CommandLineProject project(name, {{"main.mt", kMain}, {"Sum.mt", kSum}});
            requireText(project.mType("--compile", "main.mt"), "Successfully compiled", "mType --compile");
            return project;
        }

        void checkRunsAsItsSource()
        {
            const CommandLineProject project = compiledProject("mtc_run");
            for (const std::string tier : {"", "--no-jit"})
            {
                const std::string source = project.mType(tier, "main.mt");
                requireText(source, kPrinted, "mType " + tier);
                requireSame(source, project.mType(tier, "main.mtc"), "mType " + tier + " main.mtc");
                requireSame(source, project.mType("--run-cached " + tier, "main.mtc"), "mType --run-cached " + tier);
            }
            std::filesystem::copy_file(project.path("main.mtc"), project.path("UPPER.MTC"));
            requireSame(project.mType("", "main.mt"), project.mType("", "UPPER.MTC"), "mType UPPER.MTC");
        }

        void checkTakesEveryOption()
        {
            const CommandLineProject project = compiledProject("mtc_options");
            for (const std::string options : {"--gc-stats", "--jit-stats", "--no-color", "--profile",
                                              "--jit-threshold=2 --osr-threshold=3"})
            {
                for (const std::string flag : {"", "--run-cached "})
                {
                    requireText(project.mType(flag + options, "main.mtc"), kPrinted, "mType " + flag + options);
                    requireText(project.mType(flag, "main.mtc", options), kPrinted, "mType " + flag + "main.mtc " + options);
                }
            }
            const std::string benchmark = project.mType(
                "--benchmark-iterations=1 --benchmark=\"" + project.path("main.mtc").string() + "\"", "main.mtc");
            requireText(benchmark, "main.mtc", "mType --benchmark");
            requireNoText(benchmark, "Unexpected character", "mType --benchmark");
        }

        // MYT-757: the profiler is told of a return, so also of the call: of a
        // super constructor, a super method, and a call from native code or
        // from a compiled function.
        void checkProfile()
        {
            const CommandLineProject project("mtc_profile", {{"main.mt",
                "class Base {\n    public int b;\n    public constructor(int b) { this.b = b; }\n"
                "    public function twice(): int { return this.b * 2; }\n}\n"
                "class Mine extends Base {\n    public constructor() : super(4) { }\n"
                "    public function twice(): int { return super.twice() + 1; }\n"
                "    public function toString(): string { return \"mine \" + this.twice(); }\n}\n"
                "function use(int i): int { Mine mine = new Mine(); return mine.twice() + i; }\n"
                "int sum = 0;\nfor (int i = 0; i < 300; i++) { sum = sum + use(i); }\nprint(sum);\n"
                "print(new Mine());\n"}});
            for (const std::string tier : {"--no-jit", "--jit-threshold=2 --osr-threshold=3"})
            {
                const std::string output = project.mType("--profile " + tier, "main.mt");
                requireText(output, "47550\nmine 9\n", "mType --profile " + tier);
                requireNoText(output, "mismatched function exit", "mType --profile " + tier);
                for (const std::string name : {"Base::<init>/int", "Base::twice", "Mine::toString"})
                {
                    requireText(output, name, "mType --profile " + tier);
                }
            }
        }

        void checkWrongFiles()
        {
            const CommandLineProject project("mtc_wrong", {{"main.mt", "print(1);\n"},
                                                           {"shapes.mtcLib", "MTCLIB"},
                                                           {"noise.mtc", "not bytecode"},
                                                           {"user.mt", "print(0);\nimport * from \"./noise.mtc\";\n"}});
            const auto requireError = [&project](const std::string& options, const std::string& file,
                                                 const std::string& expected) {
                requireText(project.mType(options, file), expected, "mType " + options + " " + file);
            };
            for (const std::string options : {"", "--no-jit"})
            {
                requireError(options, "shapes.mtcLib", "shapes.mtcLib' is a library, not a program");
                requireError(options, "noise.mtc", "bad magic number");
                requireError(options, "missing.mtc", "error[MT-E6002]: File does not exist: ");
            }
            requireError("--run-cached", "main.mt", "--run-cached runs a .mtc file, not '");
            requireError("--run-cached", "shapes.mtcLib", "--run-cached runs a .mtc file, not '");
            requireError("--compile", "noise.mtc", "noise.mtc' is compiled already, not a source file");
            requireError("", "user.mt", "noise.mtc' is compiled already, not a source file");
            requireError("", "user.mt", "user.mt:2:");
        }
    }

    void ExeTestSuite::addCompiledScriptTests()
    {
        addCallbackTest("A .mtc File Runs As Its Source (MYT-739)", "", [](auto&) { checkRunsAsItsSource(); });
        addCallbackTest("A .mtc File Takes Every Option (MYT-739)", "", [](auto&) { checkTakesEveryOption(); });
        addCallbackTest("The Profiler Counts Every Call (MYT-757)", "", [](auto&) { checkProfile(); });
        addCallbackTest("Compiled Files In The Wrong Place (MYT-739)", "", [](auto&) { checkWrongFiles(); });
    }
}
