#include "ExeTestSuite.hpp"

#include "../testFramework/CommandLineProject.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

// MYT-694: a call that waits in compiled code goes on where it waited, however
// the program was started: from its source, from a .mtc and as an exe.
namespace tests::testSuite
{
    namespace
    {
        using namespace testFramework;

        const std::string kWork =
            "class Num {\n    public int n;\n    public constructor(int n) { this.n = n; }\n}\n"
            "class Work {\n    public static string trace = \"\";\n"
            "    public static function async inner(int i): Promise<Num> {\n"
            "        if (i >= 150) { Work::trace = Work::trace + \"i\" + i + \" \"; await delay(0); }\n"
            "        return new Num(i);\n    }\n"
            "    public static function async outer(int i): Promise<Num> {\n"
            "        int twice = i * 2;\n"
            "        if (i >= 150) { Work::trace = Work::trace + \"o\" + i + \" \"; }\n"
            "        Num got = await Work::inner(i);\n"
            "        if (i >= 150) { Work::trace = Work::trace + \"r\" + i + \" \"; }\n"
            "        return new Num(got.n + twice);\n    }\n"
            "    public static function async all(): Promise<Num> {\n"
            "        Promise<Num>[] started = new Promise<Num>[153];\n"
            "        for (int i = 0; i < 153; i++) { started[i] = Work::outer(i); }\n"
            "        int sum = 0;\n"
            "        for (int i = 0; i < 153; i++) { sum = sum + (await started[i]).n; }\n"
            "        print(Work::trace + \"sum \" + sum);\n"
            "        return new Num(sum);\n    }\n}\n";
        const std::string kPrinted = "o150 i150 o151 i151 o152 i152 r150 r151 r152 sum 34884\n";

        CommandLineProject pendingProject()
        {
            return CommandLineProject("pending_awaits", {
                {"app.mtproj", "<Project Name=\"app\" Version=\"1.0.0\">\n"
                               "<Source><Include>src/**/*.mt</Include></Source><Output Directory=\"build\" />\n</Project>\n"},
                {"src/Work.mt", kWork},
                {"src/Main.mt", "import * from \"./Work.mt\";\n@EntryPoint\nclass Main {\n"
                                "    public static function main(string[] args): void { Work::all(); }\n}\n"},
                {"script.mt", "import * from \"./src/Work.mt\";\nWork::all();\n"}});
        }

        void requirePrinted(std::string output, const std::string& command)
        {
            std::erase(output, '\r');
            requireText(output, kPrinted, command);
            if (output.find(kPrinted) != output.rfind(kPrinted))
                throw std::runtime_error(command + " printed it twice: " + output);
        }

        void checkPendingAwaits()
        {
            const CommandLineProject project = pendingProject();
            requireText(project.mType("--compile", "script.mt"), "Successfully compiled", "mType --compile");
            const std::string low = "--jit-threshold=2 --osr-threshold=3";
            for (const std::string file : {"script.mt", "script.mtc"})
            {
                for (const std::string& tier : {std::string(), std::string("--no-jit"), low})
                {
                    requirePrinted(project.mType(tier, file), "mType " + tier + " " + file);
                }
                const std::string stats = project.mType(low + " --jit-stats", file);
                requireText(stats, "Suspended at an await:  6", "mType " + low + " --jit-stats " + file);
            }
            // It has no options: the calls before the first one that waits
            // are as many as the JIT wants to see.
            requireText(project.mType("--build --exe", "app.mtproj"), "Build succeeded", "mType --build --exe");
            requirePrinted(project.runBuilt("build/app"), "the program");
        }

        // The loop of an async main gets hot, leaves compiled code whenever it
        // has to wait and goes on there; two calls wait beside it.
        const std::string kHotMain =
            "class Num {\n    public int n;\n    public constructor(int n) { this.n = n; }\n}\n"
            "@EntryPoint\nclass Main {\n    public static int beside = 0;\n"
            "    public static function async tick(int i): Promise<Num> {\n"
            "        if (i % 1000 == 999) { await delay(0); }\n        return new Num(i);\n    }\n"
            "    public static function async aside(int rounds): Promise<Num> {\n        int seen = 0;\n"
            "        for (int i = 0; i < rounds; i++) { await delay(0); seen = seen + 1; Main::beside = Main::beside + 1; }\n"
            "        return new Num(seen);\n    }\n"
            "    public static function async main(string[] args): Promise<void> {\n"
            "        Promise<Num> five = Main::aside(5);\n        Promise<Num> two = Main::aside(2);\n"
            "        int sum = 0;\n"
            "        for (int i = 0; i < 20000; i++) { sum = sum + (await Main::tick(i)).n; }\n"
            "        print(\"sum \" + sum + \" beside \" + Main::beside);\n"
            "        print((await five).n + (await two).n * 10);\n    }\n}\n";

        void checkHotAsyncMain()
        {
            const CommandLineProject project("hot_async_main", {
                {"app.mtproj", "<Project Name=\"app\" Version=\"1.0.0\">\n"
                               "<Source><Include>src/**/*.mt</Include></Source><Output Directory=\"build\" />\n</Project>\n"},
                {"src/Main.mt", kHotMain}});
            requireText(project.mType("--build --exe", "app.mtproj"), "Build succeeded", "mType --build --exe");
            std::string output = project.runBuilt("build/app");
            std::erase(output, '\r');
            if (output != "sum 199990000 beside 7\n25\n") throw std::runtime_error("the program printed: " + output);
        }
    }

    void ExeTestSuite::addPendingAwaitTests()
    {
        addCallbackTest("Exe - A Compiled Function That Waits (MYT-694)", "", [](auto&) { checkPendingAwaits(); });
        addCallbackTest("Exe - An Async Main That Awaits In A Hot Loop (MYT-694)", "", [](auto&) { checkHotAsyncMain(); });
    }
}
