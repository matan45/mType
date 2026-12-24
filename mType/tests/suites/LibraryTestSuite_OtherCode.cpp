#include "LibraryTestSuite.hpp"

#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../testFramework/CommandLineProject.hpp"
#include "../testFramework/TempProjects.hpp"
#include "../testFramework/TestTempDir.hpp"
#include "../../ast/nodes/classes/ClassNode.hpp"
#include "../../ast/nodes/statements/ProgramNode.hpp"
#include "../../environment/EnvironmentBuilder.hpp"
#include "../../lexer/Lexer.hpp"
#include "../../optimizer/Optimizer.hpp"
#include "../../parser/Parser.hpp"
#include "../../project/mtclib/MtcLibSerializer.hpp"
#include "../../services/ImportManager.hpp"
#include "../../vm/compiler/BytecodeCompiler.hpp"

// MYT-737: a program and a library may hold one class with other code. The
// declarations are the same, so both were taken, and the program ran a mix of
// the two versions. A build warns now (MT-W2003), by the fingerprint of the
// class's source text.
namespace tests::testSuite
{
    using namespace testFramework;
    namespace fs = std::filesystem;

    namespace
    {
        using Fingerprints = std::map<std::string, uint64_t>;

        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        std::string replaced(std::string text, const std::string& what, const std::string& by)
        {
            for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + by.size()))
            {
                text.replace(at, what.size(), by);
            }
            return text;
        }

        std::unique_ptr<ast::ASTNode> parsed(const std::string& text)
        {
            const std::string file = (TestTempDir::path() / "fingerprint.mt").string();
            std::ofstream(file, std::ios::binary) << text;
            lexer::Lexer lexer(file);
            return parser::Parser(lexer, nullptr).parseProgram();
        }

        // The fingerprint of the only class in `text`.
        uint64_t fingerprintOf(const std::string& text)
        {
            const auto root = parsed(text);
            for (const auto& statement : dynamic_cast<ast::ProgramNode&>(*root).getStatements())
            {
                if (const auto* node = dynamic_cast<const ast::ClassNode*>(statement.get())) return node->getCodeFingerprint();
            }
            throw std::runtime_error("no class in: " + text);
        }

        const std::string kClass = "@ToString(includeFieldNames = true)\n"
                                   "class Box<T> {\n"
                                   "    // the number\n"
                                   "    public int n = 10;\n"
                                   "    private Box<Box<T>>? inner;\n"
                                   "    public constructor() {}\n"
                                   "    public function text(): string { return \"n\" + n + $\"[{n}]\"; }\n"
                                   "}\n";

        void checkSameText()
        {
            const uint64_t expected = fingerprintOf(kClass);
            require(expected != 0, "a class of a source file should have a fingerprint");
            const std::vector<std::pair<std::string, std::string>> same = {
                {"CRLF line ends", replaced(kClass, "\n", "\r\n")},
                {"no comment", replaced(kClass, "    // the number\n", "")},
                {"another comment", replaced(kClass, "// the number", "/* how many\n there are */")},
                {"other indentation", replaced(kClass, "    ", "\t")},
                {"a space in '>>'", replaced(kClass, "Box<Box<T>>", "Box< Box<T> >")},
                {"code before and after", "int before = 1;\n" + kClass + "int after = 2;\n"},
                {"a field without its default modifier", replaced(kClass, "private ", "")},
                {"a constructor without its default modifier", replaced(kClass, "public constructor", "constructor")},
                {"the default modifier of a class", replaced(kClass, "class Box", "public class Box")},
            };
            for (const auto& [what, text] : same)
            {
                require(fingerprintOf(text) == expected, what + " should not change the fingerprint");
            }
        }

        void checkOtherText()
        {
            const uint64_t original = fingerprintOf(kClass);
            const std::vector<std::pair<std::string, std::string>> others = {
                {"another number", replaced(kClass, "= 10", "= 11")},
                {"another kind of number", replaced(kClass, "int n = 10", "float n = 10.0")},
                {"another operator", replaced(kClass, "+ n", "- n")},
                {"another string", replaced(kClass, "\"n\"", "\"m\"")},
                {"a name for a string", replaced(kClass, "\"n\"", "n")},
                {"another part of an interpolated string", replaced(kClass, "$\"[", "$\"(")},
                {"another annotation argument", replaced(kClass, "= true", "= false")},
                {"a renamed method", replaced(kClass, "text()", "show()")},
                {"another modifier of a field", replaced(kClass, "private ", "protected ")},
                {"no modifier for a public field", replaced(kClass, "public int n", "int n")},
                {"another modifier of the class", replaced(kClass, "class Box", "private class Box")},
            };
            for (const auto& [what, text] : others)
            {
                require(fingerprintOf(text) != original, what + " should change the fingerprint");
            }
        }

        // An alias is a name of its file: what counts is the class it stands for.
        void checkImportAlias()
        {
            const std::string user = "class User { public function make(): Impl { return new Impl(); } }\n";
            const uint64_t fast = fingerprintOf("import { Fast as Impl } from \"./impl.mt\";\n" + user);
            require(fast != fingerprintOf("import { Slow as Impl } from \"./impl.mt\";\n" + user),
                    "another class under the same alias is other code");
            require(fast == fingerprintOf("import { Fast as Other } from \"./impl.mt\";\n" + replaced(user, "Impl", "Other")),
                    "another alias of the same class is the same code");

            // Where a type or a function is named after the import, by a call.
            for (const std::string call : {"Impl::made()", "Impl(1)", "Impl<Int>(1)", "Impl::made<Int>(1)", "Impl::LIMIT"})
            {
                const std::string caller = "class User { public function get(): int { return " + call + "; } }\n";
                require(fingerprintOf("import { Fast as Impl } from \"./impl.mt\";\n" + caller) !=
                            fingerprintOf("import { Slow as Impl } from \"./impl.mt\";\n" + caller),
                        "another symbol under the same alias is other code in " + call);
            }
        }

        // A member or a variable that has the name of an alias is not the import.
        void checkMemberNamedLikeAlias()
        {
            const std::string shape = "class Shape {\n    public int size;\n    public constructor(int size) { this.size = size; }\n"
                                      "    public function area(Shape other): int {\n        int side = other.size;\n"
                                      "        return side * this.size + other.side(size);\n    }\n"
                                      "    public function side(int n): int { return n; }\n}\n";
            const uint64_t plain = fingerprintOf(shape);
            require(plain == fingerprintOf("import { Fast as size } from \"./impl.mt\";\n" + shape),
                    "an alias with the name of a field and a parameter should not change the fingerprint");
            require(plain == fingerprintOf("import { Fast as side } from \"./impl.mt\";\n" + shape),
                    "an alias with the name of a variable and a method should not change the fingerprint");
        }

        Fingerprints fingerprintsOf(const vm::bytecode::BytecodeProgram& program)
        {
            Fingerprints result;
            for (const auto& metadata : program.getClasses()) result[metadata.name] = metadata.codeFingerprint;
            return result;
        }

        // Every pass that rebuilds a class has work here.
        const std::string kPasses = "@Builder\nclass Box { public int width; public int height; }\n"
                                    "class Dead {\n"
                                    "    public static function n(): int {\n"
                                    "        if (false) { print(\"never\"); }\n"
                                    "        return 1 + 2;\n"
                                    "    }\n}\n"
                                    "print(Dead::n());\n";

        vm::bytecode::BytecodeProgram compiled(const optimizer::OptimizationConfig& config)
        {
            const auto environment = environment::EnvironmentBuilder().build();
            auto root = optimizer::Optimizer(config).optimize(parsed(kPasses), environment);
            return vm::compiler::BytecodeCompiler(environment, true).compile(root.get());
        }

        void checkPassesAndFiles()
        {
            const auto release = compiled(optimizer::OptimizationConfig::forRelease());
            const auto expected = fingerprintsOf(release);
            const auto plain = fingerprintsOf(compiled(optimizer::OptimizationConfig::noOptimization()));
            for (const std::string name : {"Box", "Dead"})
            {
                require(expected.at(name) != 0, name + " should have a fingerprint");
                require(expected.at(name) == plain.at(name), name + ": the optimizer should not change the fingerprint");
            }
            require(expected.at("BoxBuilder") == 0, "a generated class has no source text");

            std::stringstream file;
            release.serialize(file);
            require(fingerprintsOf(vm::bytecode::BytecodeProgram::deserialize(file)) == expected,
                    "a .mtc file should keep the fingerprints");
        }

        // One source file in a library and in a program.
        void checkLibraryAndProgram()
        {
            const std::string source = "import * from \"collections/ArrayList.mt\";\n"
                                       "class Names { public static ArrayList<Object> all = new ArrayList<Object>(); }\n";
            TempProjects projects("fingerprints");
            std::ifstream file(projects.library("Lib", replaced(source, "\n", "\r\n")), std::ios::binary);
            const auto library = fingerprintsOf(project::mtclib::MtcLibSerializer::deserialize(file).bytecodeProgram);
            file.close();
            require(library.size() > 5, "the library should bring classes of the standard library");
            for (const auto& [name, fingerprint] : library) require(fingerprint != 0, name + " should have a fingerprint");
            require(library == fingerprintsOf(projects.program(source)), "library and program should agree on every class");
        }

        // Each class differs in another place when N is another number.
        const std::string kShared = "interface Num { function get(): int; }\n"
                                    "class InstanceBody { public constructor() {} public function n(): int { return N; } }\n"
                                    "class StaticBody { public static function n(): int { return N; } }\n"
                                    "class StaticValue { public static int n = N; }\n"
                                    "class FieldValue { public int n = N; public constructor() {} }\n"
                                    "class ConstructorBody { public int n; public constructor() { this.n = N; } }\n"
                                    "class LambdaBody { public static function n(): int { Num num = () -> N; return num.get(); } }\n"
                                    "class Unchanged { public static function n(): int { if (false) { print(0); } return 7; } }\n";
        const std::string kUser = "import * from \"./Shared.mt\";\nimport * from \"collections/ArrayList.mt\";\n"
                                  "class NAME {\n"
                                  "    public static function sum(): int {\n"
                                  "        ArrayList<Object> list = new ArrayList<Object>();\n"
                                  "        return new InstanceBody().n() + StaticBody::n() + new FieldValue().n +\n"
                                  "               new ConstructorBody().n + LambdaBody::n() + Unchanged::n() + list.size();\n"
                                  "    }\n}\n";
        const std::string kMain = "import * from \"./Shared.mt\";\nimport lib \"One\";\n"
                                  "@EntryPoint\nclass Main {\n"
                                  "    public static function main(string[] args): void {\n"
                                  "        print(\"program: \" + StaticBody::n() + \", library: \" + One::sum());\n"
                                  "    }\n}\n";

        std::string projectText(const std::string& name, const std::vector<std::string>& packages = {})
        {
            std::string text = "<Project Name=\"" + name + "\" Version=\"1.0.0\">\n"
                               "<Source><Include>src/*.mt</Include></Source>\n<Output Directory=\"build\" />\n"
                               "<Imports><SearchPath>" + fs::absolute("mType/tests/testFiles/lib").generic_string() +
                               "</SearchPath></Imports>\n<Dependencies>\n";
            for (const auto& package : packages) text += "<Package Name=\"" + package + "\" Version=\"1.0.0\" />\n";
            return text + "</Dependencies>\n</Project>\n";
        }

        // A program in app/ with version `program` of the shared file, and a
        // library for each of `libraries` (name -> version).
        CommandLineProject projectsWith(const std::string& name, const std::string& program, const std::string& main,
                                        const std::vector<std::pair<std::string, std::string>>& libraries)
        {
            std::vector<std::string> packages;
            CommandLineProject::Files files = {{"app/src/Main.mt", main}, {"app/src/Shared.mt", program}};
            for (const auto& [library, shared] : libraries)
            {
                packages.push_back(library);
                files[library + "/" + library + ".mtproj"] = projectText(library);
                files[library + "/src/" + library + ".mt"] = replaced(kUser, "NAME", library);
                files[library + "/src/Shared.mt"] = shared;
            }
            files["app/app.mtproj"] = projectText("app", packages);
            CommandLineProject projects(name, files);
            fs::create_directories(projects.path("app/libs"));
            for (const auto& library : packages)
            {
                const std::string output = projects.mType("--build --lib", library + "/" + library + ".mtproj");
                requireText(output, "Build succeeded", "mType --build --lib");
                requireNoText(output, "warning[", "mType --build --lib");
                fs::copy_file(projects.path(library + "/build/" + library + ".mtcLib"),
                              projects.path("app/libs/" + library + ".mtcLib"));
            }
            return projects;
        }

        std::string version(const std::string& number)
        {
            return replaced(kShared, "N;", number + ";");
        }

        void requireOnce(const std::string& output, const std::string& text)
        {
            requireText(output, text, "mType --build");
            require(output.find(text) == output.rfind(text), "expected only one \"" + text + "\", got: " + output);
        }

        void checkOtherCode()
        {
            const auto projects = projectsWith("other_code", version("2"), kMain, {{"One", version("1")}});
            for (const std::string options : {"--build", "--build --exe"})
            {
                const std::string output = projects.mType(options, "app/app.mtproj");
                requireOnce(output, "warning[MT-W2003]");
                requireText(output, "library 'One' was built with another version of 6 classes of this program: InstanceBody, "
                                    "StaticBody, StaticValue, FieldValue, ConstructorBody and LambdaBody\n", "mType " + options);
                requireText(output, "Shared.mt:2:7", "mType " + options);
                requireText(output, "help: build both with the same Shared.mt", "mType " + options);
                requireText(output, "Build succeeded", "mType " + options);
            }
            const std::string printed = projects.runBuilt("app/build/app");
            requireText(printed, "program: 2, library: 12", "the program");
            requireNoText(printed, "W2003", "the program");
        }

        // --build compiles each source file by itself; they need different classes.
        void checkOneWarningForManyFiles()
        {
            const std::string split = "class A { public static function n(): int { return N; } }\n";
            const auto projects = projectsWith("other_code_files", version("1"), kMain, {{"One", version("1") }});
            projects.add("app/src/Shared.mt", version("2"));
            projects.add("app/src/Part.mt", replaced(split, "N", "2"));
            projects.add("app/src/First.mt", "import {StaticBody} from \"./Shared.mt\";\nprint(StaticBody::n());\n");
            requireOnce(projects.mType("--build", "app/app.mtproj"), "warning[MT-W2003]");
        }

        void checkSameCode()
        {
            const std::string shared = version("1");
            const std::string spelled = "// The program's copy.\n" + replaced(replaced(shared, "{ ", "{\n\t"), "\n", "\r\n");
            const auto projects = projectsWith("same_code", spelled, kMain, {{"One", shared}});
            for (const std::string options : {"--build", "--build --exe"})
            {
                const std::string output = projects.mType(options, "app/app.mtproj");
                requireText(output, "Build succeeded", "mType " + options);
                requireNoText(output, "warning[", "mType " + options);
            }
        }

        // The program uses neither version itself.
        void checkTwoLibraries()
        {
            const std::string main = "import lib \"One\";\nimport lib \"Two\";\n@EntryPoint\nclass Main {\n"
                                     "    public static function main(string[] args): void {\n"
                                     "        print(\"one: \" + One::sum() + \", two: \" + Two::sum());\n    }\n}\n";
            const auto projects = projectsWith("other_code_libraries", "class Unrelated {}\n", main,
                                               {{"One", version("1")}, {"Two", version("2")}});
            for (const std::string options : {"--build", "--build --exe"})
            {
                const std::string output = projects.mType(options, "app/app.mtproj");
                requireOnce(output, "warning[MT-W2003]");
                requireText(output, "were built with different versions of 6 classes: InstanceBody", "mType " + options);
                requireText(output, "'One'", "mType " + options);
                requireText(output, "'Two'", "mType " + options);
            }
            requireText(projects.runBuilt("app/build/app"), "one: 12, two: 17", "the program");
        }

        // Another declaration is an error, and that is all there is to say.
        void checkOtherDeclaration()
        {
            const std::string program = replaced(version("2"), "class StaticValue {", "class StaticValue { public int more;");
            const auto projects = projectsWith("other_declaration", program, kMain, {{"One", version("1")}});
            const std::string output = projects.mType("--build --exe", "app/app.mtproj");
            requireText(output, "class 'StaticValue' is declared by the program (", "mType --build --exe");
            requireText(output, "Build failed", "mType --build --exe");
            requireNoText(output, "W2003", "mType --build --exe");
        }
    }

    void LibraryTestSuite::setupOtherCodeTests()
    {
        const std::vector<std::pair<std::string, std::function<void()>>> tests = {
            {"A class's fingerprint: the same text", checkSameText},
            {"A class's fingerprint: another text", checkOtherText},
            {"A class's fingerprint: import aliases", checkImportAlias},
            {"A class's fingerprint: a member named like an alias", checkMemberNamedLikeAlias},
            {"A class's fingerprint: optimizer and .mtc file", checkPassesAndFiles},
            {"A class's fingerprint: library and program", checkLibraryAndProgram},
            {"Other code in the library", checkOtherCode},
            {"Other code in the library, many source files", checkOneWarningForManyFiles},
            {"The same code in the library", checkSameCode},
            {"Other code in two libraries", checkTwoLibraries},
            {"Another declaration in the library", checkOtherDeclaration},
        };
        for (const auto& [name, check] : tests)
        {
            addCallbackTest("MYT-737 " + name, "", [check](services::ScriptAPI&) { check(); });
        }
    }
}
