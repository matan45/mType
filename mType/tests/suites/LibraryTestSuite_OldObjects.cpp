#include "LibraryTestSuite.hpp"
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include "../testFramework/TempProjects.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../runtime/EventLoop.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/jit/ic/InlineCacheTypes.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-745: an object can outlive the library that declared its class. The
// methods of that class have no code then, and those of a version of the
// library loaded since are not its own: every way to call one says so, in both
// tiers and however warm the site is. What needs no code of the library still
// answers.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;
    namespace fs = std::filesystem;

    namespace
    {
        std::string replaced(std::string text, const std::string& what, const std::string& with)
        {
            for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + with.size()))
                text.replace(at, what.size(), with);
            return text;
        }

        // An expression over `k`, which holds objects of the first version,
        // and `j`, 1201 or a counter that ends there; what it answers while
        // their library is loaded, what from its unload on ('!': an error), and
        // what it answers for objects of the second version.
        struct Question
        {
            std::string expression;
            std::string before;
            std::string after;
            std::string second;
        };

        std::string gone(const std::string& className)
        {
            return "library 'CellLib', which declared class '" + className + "', is no longer loaded";
        }

        std::string refused(const std::string& className, const std::string& method)
        {
            return "!Cannot call " + className + "::" + method + ": " + gone(className);
        }

        std::vector<Question> questions()
        {
            const std::string noLambda =
                "!Cannot call this lambda: the program or library that created it is no longer loaded";
            return {
                {"k.cell.tag()", "1:3", refused("Cell", "tag"), "2:3"},
                {"\"\" + k.shape.area()", "30", refused("Cell", "area"), "300"},
                {"k.base.tag()", "1:3", refused("Cell", "tag"), "2:3"},
                {"k.cells[j % 5].tag()", "1:sub1", refused("Cell1", "tag"), "2:sub1"},
                {"k.cell.name()", "1name103", refused("Base", "name"), "2name103"},
                {"k.cell.up()", "1name103", refused("Cell", "up"), "2name103"},
                {"k.cell.again().tag()", "1:4", refused("Cell", "again"), "2:4"},
                {"\"\" + (k.cell.count() > 0)", "true", refused("Cell", "count"), "true"},
                {"\"\" + k.cell.adder().apply(2)", "23", refused("Cell", "adder"), "203"},
                {"\"\" + k.kept.apply(2)", "23", noLambda, "203"},
                {"\"\" + k.point.sum()", "13", refused("Point", "sum"), "103"},
                {"\"\" + App::sum(k.bag)", "60", refused("Bag", "iterator"), "600"},
                {"\"\" + App::walk(k.steps)", "0", refused("BagSteps", "hasNext"), "0"},
                {"k.failure.code()", "1code", refused("Failure", "code"), "2code"},
                // Called by the runtime.
                {"\"\" + k.cell", "Cell1(3)", refused("Cell", "toString"), "Cell2(3)"},
                {"\"\" + k.cell.equals(k.same)", "true", refused("Cell", "equals"), "true"},
                {"\"\" + k.cell.hashCode()", "13", refused("Cell", "hashCode"), "103"},
                {"\"\" + k.map.get(k.cell)", "7", refused("Cell", "hashCode"), "7"},
                {"\"\" + k.plain.equals(k.plain)", "true", refused("Plain", "equals"), "true"},  // the compiler's
                {"k.cell.getClass().getName()", "Cell", "!getClass: " + gone("Cell"), "Cell"},
                // Without code of the library: fields, names of types, what is
                // inherited from the program, what Object answers.
                {"\"\" + k.cell.n + k.cell.id + k.base.id + k.point.x", "31031031", "31031031", "31031031"},
                {"App::write(k.cell, j)", "1201", "1201", "1201"},
                {"App::types(k.object)", "truetruetruefalse", "truetruetruefalse", "truetruetruefalse"},
                {"\"\" + ((Cell) k.object).n + ((Shape) k.object == k.shape)", "3true", "3true", "3true"},
                {"\"\" + (k.cell == k.same) + (k.cell != k.same)", "falsetrue", "falsetrue", "falsetrue"},
                {"k.failure.getMessage()", "1failed", "1failed", "2failed"},
                {"App::caught(k.failure)", "caught 1failed", "caught 1failed", "caught 2failed"},
                {"\"\" + (k.plain.toString() == k.plain.toString())", "true", "true", "true"},
            };
        }

        // Version 2 has other fields before the ones of version 1.
        std::string librarySource(const std::string& version, const std::string& factor, const std::string& padding)
        {
            std::string source = R"mt(import * from "exceptions/Exception.mt";
import * from "primitives/Int.mt";
import * from "Iterable.mt";
interface Shape { function area(): int; }
interface Adder { function apply(int v): int; }
class Base {
@PAD  public int id;
  public constructor(int id) { this.id = id; }
  public function name(): string { return "@Vname" + this.id; }
  public function tag(): string { return "@Vbase"; }
}
class Cell extends Base implements Shape {
  public static int made = 0;
  public int n;
  public constructor(int n) : super(n + 100) { this.n = n; Cell::made = Cell::made + 1; }
  @Override
  public function tag(): string { return "@V:" + this.n; }
  public function area(): int { return this.n * @F; }
  public function up(): string { return super.name(); }
  public function again(): Cell { return new Cell(this.n + 1); }
  public function count(): int { return Cell::made; }
  public function adder(): Adder { return x -> x * @F + this.n; }
  @Override
  public function toString(): string { return "Cell@V(" + this.n + ")"; }
  @Override
  public function equals(Object o): bool { return o isClassOf Cell && ((Cell) o).n == this.n; }
  @Override
  public function hashCode(): int { return this.n + @F; }
}
class Plain { public int a; public constructor(int a) { this.a = a; } }
class Failure extends Exception {
  public constructor(string m) : super(m) {}
  public function code(): string { return "@Vcode"; }
}
value class Tile {
  public int @SIDE;
  public constructor(int side) { this.@SIDE = side; }
}
value class Point {
  public int x; public int y;
  public constructor(int x, int y) { this.x = x; this.y = y; }
  public function sum(): int { return this.x + this.y + @F; }
}
class BagSteps implements Iterator<Int> {
  int i = 0;
  public constructor(int i) { this.i = i; }
  public function hasNext(): bool { return this.i < 3; }
  public function next(): Int { this.i = this.i + 1; return new Int(this.i * @F); }
  public function close(): void {}
}
class Bag implements Iterable<Int> {
  public constructor() {}
  public function iterator(): Iterator<Int> { return new BagSteps(0); }
  public function toArray(): Int[] { return new Int[0]; }
}
class Cells {
  public static function failed(): Failure { return new Failure("@Vfailed"); }
  public static function make(int kind): Cell {
)mt";
            std::string kinds;
            for (const std::string kind : {"1", "2", "3", "4"})
            {
                source += "    if (kind == " + kind + ") { return new Cell" + kind + "(0); }\n";
                kinds += "class Cell" + kind + " extends Cell {\n  public constructor(int n) : super(n) {}\n"
                         "  @Override\n  public function tag(): string { return \"@V:sub" + kind + "\"; }\n}\n";
            }
            source += "    return new Cell(3);\n  }\n}\n" + kinds;
            return replaced(replaced(replaced(replaced(source, "@V", version), "@F", factor), "@PAD", padding), "@SIDE",
                            "side" + version);
        }

        // An object of each kind, made by the library loaded then.
        const std::string kKeptSource = R"mt(import * from "exceptions/Exception.mt";
import * from "exceptions/IllegalStateException.mt";
import * from "primitives/Int.mt";
import * from "collections/HashMap.mt";
import * from "reflect/Class.mt";
import lib "CellLib";
class Kept {
  public Cell cell = Cells::make(0);
  public Cell same = Cells::make(0);
  public Cell[] cells = new Cell[5];
  public Shape shape = this.cell;
  public Base base = this.cell;
  public Object object = this.cell;
  public Adder kept = this.cell.adder();
  public Point point = new Point(1, 2);
  public Plain plain = new Plain(5);
  public Tile tile = new Tile(4);
  public Bag bag = new Bag();
  public BagSteps steps = new BagSteps(3);
  public Failure failure = Cells::failed();
  public HashMap<Cell, Int> map = new HashMap<Cell, Int>();
  public constructor() {
    for (int kind = 0; kind < 5; kind++) { this.cells[kind] = Cells::make(kind); }
    this.map.put(this.cell, new Int(7));
  }
}
)mt";

        enum class Start { Exe, Script };

        struct Versions
        {
            fs::path first;
            fs::path second;
        };

        Versions buildVersions(TempProjects& projects)
        {
            return {projects.library("CellLib", librarySource("1", "10", "")),
                    projects.library("CellLib", librarySource("2", "100",
                        "  public string pad = \"p\";\n  public int pad2 = 77;\n"), "second")};
        }

        // Asks question `what` once, often enough for the JIT, and in a loop
        // whose library is replaced while it runs (compiled by OSR then).
        std::string questionFunctions(const std::vector<Question>& questions)
        {
            std::string ask = "  public static function ask(int what, Kept k, int j): string {\n";
            std::string swapped = "  public static function swapped(int what, Kept k): string {\n";
            std::string loops;
            for (size_t what = 0; what < questions.size(); ++what)
            {
                const std::string number = std::to_string(what);
                ask += "    if (what == " + number + ") { return " + questions[what].expression + "; }\n";
                swapped += "    if (what == " + number + ") { return App::loop" + number + "(k); }\n";
                loops += "  public static function loop" + number + "(Kept k): string {\n    string s = \"\";\n"
                         "    for (int j = 0; j < 1202; j++) {\n      App::at = j;\n      s = " +
                         questions[what].expression + ";\n      if (j == 1200) { App::swap(); }\n    }\n    return s;\n  }\n";
            }
            return ask + "    return \"\";\n  }\n" + swapped + "    return \"\";\n  }\n" + loops;
        }

        // App.run answers one line per question and occasion.
        std::string appSource(const std::vector<Question>& questions)
        {
            const std::string source = kKeptSource + R"mt(class App {
  public static int at = 0;
  public static string report = "";
  public static function sum(Bag bag): int { int t = 0; for (Int i : bag) { t = t + i.getValue(); } return t; }
  public static function walk(BagSteps steps): int { int t = 0; while (steps.hasNext()) { t = t + 1; } return t; }
  public static function write(Cell cell, int j): string { int n = cell.n; cell.n = j; string s = "" + cell.n; cell.n = n; return s; }
  public static function types(Object o): string {
    return "" + (o isClassOf Cell) + (o isClassOf Shape) + (o isClassOf Base) + (o isClassOf Plain);
  }
  public static function caught(Failure f): string {
    try { throw f; } catch (Failure e) { return "caught " + e.getMessage(); }
  }
  public static function during(Kept k): string {
    int t = 0;
    try {
      for (Int i : k.bag) { t = t + i.getValue(); if (t == 30) { App::swap(); } }
    } catch (IllegalStateException e) { return t + "!" + e.getMessage(); }
    return "" + t;
  }
  public static function load(string path): void { loadLibrary(path); }
  public static function swap(): void { unloadLibrary("CellLib"); App::load("@SECOND"); }
@QUESTIONS
  public static function many(int what, Kept k, int n): string {
    string s = "";
    for (int i = 0; i < n; i++) { s = App::ask(what, k, 1201); }
    return s;
  }
  public static function tell(string when, Kept k, int n): void {
    for (int what = 0; what < @COUNT; what++) {
      string s = "";
      try { s = App::many(what, k, n); } catch (IllegalStateException e) { s = "!" + e.getMessage(); }
      App::report = App::report + when + "\n" + s + "\n";
    }
  }
  public static function run(): string {
    App::load("@FIRST");
    Kept k = new Kept();
    App::tell("loaded", k, 700);
    unloadLibrary("CellLib");
    App::tell("unloaded", k, 1);
    App::tell("unloaded, often", k, 700);
    App::load("@SECOND");
    App::tell("replaced", k, 1);
    App::tell("replaced, often", k, 700);
    App::tell("the new version", new Kept(), 700);
    App::tell("beside the new version", k, 700);
    unloadLibrary("CellLib");
    App::load("@FIRST");
    App::tell("loaded again", k, 700);
    for (int what = 0; what < @COUNT; what++) {
      Kept own = new Kept();
      string s = "";
      try { s = App::swapped(what, own); } catch (IllegalStateException e) { s = "!" + e.getMessage(); }
      App::report = App::report + "in a loop, until " + App::at + "\n" + s + "\n";
      unloadLibrary("CellLib");
      App::load("@FIRST");
    }
    App::report = App::report + "in a for-each\n" + App::during(new Kept()) + "\n";
    return App::report;
  }
}
)mt";
            return replaced(replaced(source, "@QUESTIONS\n", questionFunctions(questions)),
                            "@COUNT", std::to_string(questions.size()));
        }

        // @FIRST and @SECOND are the versions of the script's library.
        std::string withVersions(TempProjects& projects, const std::string& script)
        {
            const Versions versions = buildVersions(projects);
            return replaced(replaced(script, "@FIRST", versions.first.generic_string()),
                            "@SECOND", versions.second.generic_string());
        }

        // Runs the script as an exe does, or as a .mtc is run. What App.run
        // returns.
        std::string runApp(ScriptInterpreter& interp, TempProjects& projects, const std::string& script, Start start)
        {
            const std::string source = withVersions(projects, script);
            value::Value report;
            if (start == Start::Exe)
            {
                interp.loadFromProgram(projects.program(source, "CellLib"), true);
                report = interp.callStaticMethod("App", "run", {});
            }
            else
            {
                interp.runFromProgram(projects.program(source + "App::run();\n", "CellLib"));
                report = interp.getStaticField("App", "report");
            }
            if (!value::isAnyString(report)) throw std::runtime_error("App::run should report");
            return std::string(value::asStringView(report));
        }

        void checkAnswers(const std::string& report, const std::vector<Question>& questions)
        {
            std::istringstream lines(report);
            const auto check = [&](const std::string& occasion, const std::string Question::*expected) {
                for (const auto& question : questions)
                {
                    const bool loops = occasion.starts_with("in a loop");
                    const std::string wanted = question.*expected;
                    std::string when, got;
                    std::getline(lines, when);
                    std::getline(lines, got);
                    // The first call after the library is gone is refused.
                    if (when != occasion + (loops ? "1201" : "") || got != wanted)
                        throw std::runtime_error(question.expression + ", " + when + ": expected '" + wanted + "' " +
                                                 occasion + ", got '" + got + "'");
                }
            };
            check("loaded", &Question::before);
            for (const std::string occasion : {"unloaded", "unloaded, often", "replaced", "replaced, often"})
                check(occasion, &Question::after);
            check("the new version", &Question::second);
            check("beside the new version", &Question::after);
            check("loaded again", &Question::after);
            check("in a loop, until ", &Question::after);
            std::string when, got;
            std::getline(lines, when);
            std::getline(lines, got);
            const std::string wanted = "30" + refused("BagSteps", "hasNext");
            if (when != "in a for-each" || got != wanted)
                throw std::runtime_error(when + ": expected '" + wanted + "', got '" + got + "'");
        }

        void checkOldObjects(ScriptInterpreter& interp, Start start)
        {
            TempProjects projects("old_objects");
            const auto asked = questions();
            checkAnswers(runApp(interp, projects, appSource(asked), start), asked);
        }

        // Reflection, equality of contents, and an async call of the program
        // that waits while the library is replaced.
        const std::string kOtherSource = kKeptSource + R"mt(class App {
  public static string report = "";
  public static Kept? old = null;
  public static function kept(): Kept {
    Kept? k = App::old;
    if (k == null) { throw new IllegalStateException("no object was kept"); }
    return k;
  }
  public static function add(string line): void { App::report = App::report + line + "\n"; }
  public static function reflect(int what, Kept k): string {
    Object[] none = new Object[0];
    if (what == 0) { return "" + Class::forName("Cell").getMethod("tag", 0).invoke(k.cell, none); }
    if (what == 1) { return "" + Class::forName("Cell").getField("n").get(k.cell); }
    if (what == 2) { return "" + Class::forName("Shape").getMethod("area", 0).invoke(k.cell, none); }
    if (what == 3) { return "" + Class::forName("Object").getMethod("toString", 0).invoke(k.cell, none); }
    if (what == 4) { return "" + Class::forName("Exception").getMethod("getMessage", 0).invoke(k.failure, none); }
    return "" + (Class::forName("Cell") == k.cell.getClass());
  }
  public static function tell(Kept k): void {
    for (int what = 0; what < 6; what++) {
      string s = "";
      try { s = App::reflect(what, k); } catch (Exception e) { s = e.getClass().getName() + " " + e.getMessage(); }
      App::add(s);
    }
  }
  public static function prepare(): void {
    loadLibrary("@FIRST");
    App::old = new Kept();
  }
  public static function async waits(): Promise<Int> {
    Kept k = App::kept();
    App::add("waits: " + k.cell.tag());
    await delay(5);
    try { App::add("resumed: " + k.cell.tag()); } catch (IllegalStateException e) { App::add("resumed: " + e.getMessage()); }
    return new Int(0);
  }
  public static function run(): string {
    Kept old = App::kept();
    unloadLibrary("CellLib");
    loadLibrary("@SECOND");
    Kept now = new Kept();
    App::tell(old);
    App::tell(now);
    App::add("" + (old.point == now.point) + (old.tile == now.tile) + (now.tile == new Kept().tile));
    return App::report;
  }
}
)mt";

        void requireText(const std::string& got, const std::string& expected, const std::string& what)
        {
            if (got != expected)
                throw std::runtime_error(what + ": expected\n" + expected + "\ngot\n" + got);
        }

        void checkOtherUses(ScriptInterpreter& interp)
        {
            TempProjects projects("old_objects_other");
            interp.loadFromProgram(projects.program(withVersions(projects, kOtherSource), "CellLib"), true);
            interp.callStaticMethod("App", "prepare", {});
            interp.getVM()->invokeStaticMethod("App", "waits", {});  // up to its await
            interp.callStaticMethod("App", "run", {});
            interp.getVM()->ensureEventLoop()->run();
            const value::Value report = interp.getStaticField("App", "report");
            const std::string receiver = "IllegalArgumentException Receiver of type Cell is not an instance of Cell ";
            requireText(std::string(value::asStringView(report)),
                        "waits: 1:3\n" +
                        receiver + "(Cell.tag()): " + gone("Cell") + "\n" +
                        receiver + "(Cell.n): " + gone("Cell") + "\n" +
                        "IllegalStateException Cannot call Cell::area: " + gone("Cell") + "\n" +
                        "IllegalStateException Cannot call Cell::toString: " + gone("Cell") + "\n" +
                        "1failed\nIllegalStateException getClass: " + gone("Cell") + "\n" +
                        "2:3\n3\n300\nCell2(3)\n2failed\ntrue\n" +
                        "truefalsetrue\n" +
                        "resumed: Cannot call Cell::tag: " + gone("Cell") + "\n", "App::report");
        }

        // The library is the only one with these collections and boxes. A box
        // is the number it holds, so the Int loaded now serves an old one.
        void checkOldCollections(ScriptInterpreter& interp)
        {
            const std::string stock = "import * from \"collections/HashMap.mt\";\nimport * from \"collections/ArrayList.mt\";\n"
                "import * from \"primitives/Int.mt\";\n"
                "class Stock {\n  public HashMap<Int, Int> map = new HashMap<Int, Int>();\n"
                "  public ArrayList<Int> list = new ArrayList<Int>();\n  public Int one = new Int(@V);\n"
                "  public constructor() { this.map.put(new Int(1), new Int(@V)); this.list.add(new Int(@V)); }\n}\n";
            const std::string app = R"mt(import * from "exceptions/IllegalStateException.mt";
import lib "StockLib";
class App {
  public static string report = "";
  public static function sum(ArrayList<Int> list): int { int t = 0; for (Int i : list) { t = t + i.getValue(); } return t; }
  public static function ask(int what, Stock k): string {
    if (what == 0) { return "" + k.map.size(); }
    if (what == 1) { return "" + k.map.get(1); }
    if (what == 2) { return "" + k.list.get(0); }
    if (what == 3) { return "" + App::sum(k.list); }
    return "" + k.one + (k.one + 1) + k.one.equals(k.one) + k.one.toString();
  }
  public static function tell(Stock k): void {
    for (int what = 0; what < 5; what++) {
      string s = "";
      try { for (int i = 0; i < 700; i++) { s = App::ask(what, k); } } catch (IllegalStateException e) { s = e.getMessage(); }
      App::report = App::report + s + "\n";
    }
  }
  public static function run(): string {
    loadLibrary("@FIRST");
    Stock old = new Stock();
    App::tell(old);
    unloadLibrary("StockLib");
    loadLibrary("@SECOND");
    App::tell(old);
    App::tell(new Stock());
    return App::report;
  }
}
)mt";
            TempProjects projects("old_collections");
            const fs::path first = projects.library("StockLib", replaced(stock, "@V", "5"));
            const fs::path second = projects.library("StockLib", replaced(stock, "@V", "6"), "second");
            interp.loadFromProgram(projects.program(replaced(replaced(app, "@FIRST", first.generic_string()),
                                                             "@SECOND", second.generic_string()), "StockLib"), true);
            const auto refusal = [](const std::string& className, const std::string& method) {
                return "Cannot call " + className + "::" + method + ": library 'StockLib', which declared class '" +
                       className + "', is no longer loaded\n";
            };
            requireText(std::string(value::asStringView(interp.callStaticMethod("App", "run", {}))),
                        "1\n5\n5\n5\n56true5\n" + refusal("HashMap", "size") + refusal("HashMap", "get") +
                        refusal("ArrayList", "get") + refusal("ArrayList", "iterator") + "56true5\n" +
                        "1\n6\n6\n6\n67true6\n", "App::report");
        }

        std::string errorOf(const std::function<value::Value()>& call)
        {
            try
            {
                call();
            }
            catch (const std::exception& e)
            {
                return e.what();
            }
            return "no error";
        }

        void requireError(const std::function<value::Value()>& call, const std::string& expected)
        {
            const std::string got = errorOf(call);
            if (got.find(expected) == std::string::npos)
                throw std::runtime_error("expected the error '" + expected + "', got '" + got + "'");
        }

        int64_t intField(ScriptInterpreter& interp, const value::Value& object, const std::string& field)
        {
            return value::asInt(interp.getVM()->getField(value::asObject(object), field));
        }

        // An object native code kept: its fields stay, its methods are gone.
        void checkHostCalls(ScriptInterpreter& interp)
        {
            TempProjects projects("old_objects_host");
            const Versions versions = buildVersions(projects);
            loadWithLibraries(interp, projects.program("class Idle { }\n"), {versions.first});
            const value::Value cell = interp.createObject("Cell", {value::Value(int64_t{3})});
            const value::Value plain = interp.createObject("Plain", {value::Value(int64_t{3})});
            const value::Value lambda = interp.callMethod(cell, "adder");
            const std::string text(value::asStringView(interp.callMethod(plain, "toString")));
            const std::vector<std::string> methods = {"tag", "toString", "hashCode"};
            for (const auto& method : methods) interp.callMethod(cell, method);
            interp.unloadLibrary("CellLib");
            for (int round = 0; round < 2; ++round)
            {
                for (const auto& method : methods)
                    requireError([&] { return interp.callMethod(cell, method); },
                                 "Cannot call Cell::" + method + ": " + gone("Cell"));
                requireError([&] { return interp.callLambda(lambda, {value::Value(int64_t{2})}); },
                             "Cannot call this lambda: the program or library that created it is no longer loaded");
                interp.getVM()->setField(value::asObject(cell), "n", value::Value(int64_t{9 + round}));
                if (intField(interp, cell, "n") != 9 + round || intField(interp, cell, "id") != 103)
                    throw std::runtime_error("the fields of an old object should stay usable");
                requireText(std::string(value::asStringView(interp.callMethod(plain, "toString"))), text, "Object's toString");
                if (round > 0) break;
                interp.loadLibraryWithDependencies(versions.second.string());
                interp.runStaticInitializersForLoadedPrograms();
            }
            const value::Value fresh = interp.createObject("Cell", {value::Value(int64_t{3})});
            requireText(std::string(value::asStringView(interp.callMethod(fresh, "tag"))), "2:3", "the new version");
        }

        // A rebuild replaces the program that declared the class.
        void checkRebuiltProgram(ScriptInterpreter& interp)
        {
            TempProjects projects("old_objects_rebuild");
            const auto program = [&](const std::string& version) {
                return projects.program("class Cell {\n  public constructor() {}\n  public function tag(): string { return \"" +
                                        version + "\"; }\n}\n");
            };
            loadWithLibraries(interp, program("1"), {});
            const value::Value cell = interp.createObject("Cell", {});
            interp.resetForRebuild();
            loadWithLibraries(interp, program("2"), {});
            requireError([&] { return interp.callMethod(cell, "tag"); },
                         "Cannot call Cell::tag: the program that declared class 'Cell' was replaced");
            requireText(std::string(value::asStringView(interp.callMethod(interp.createObject("Cell", {}), "tag"))), "2",
                        "the new program");
        }

        // An inline cache finds a class by its address, which a class loaded
        // later may get: it takes no unloaded one and forgets those it had.
        void checkCachesForget(ScriptInterpreter&)
        {
            std::vector<std::unique_ptr<runtimeTypes::klass::ClassDefinition>> classes;
            vm::jit::ic::MethodInlineCache methods;
            for (int i = 0; i < 12; ++i)
            {
                classes.push_back(std::make_unique<runtimeTypes::klass::ClassDefinition>("C" + std::to_string(i)));
                vm::jit::ic::MethodICEntry entry;
                entry.shape = classes.back().get();
                if (!methods.addEntry(entry)) throw std::runtime_error("a loaded class should be cached");
            }
            for (int i = 0; i < 12; i += 2) classes[i]->markUnloaded();
            methods.forgetUnloaded();
            for (int i = 0; i < 12; ++i)
            {
                if ((methods.lookup(classes[i].get()) != nullptr) != (i % 2 == 1))
                    throw std::runtime_error("exactly the loaded classes should stay cached");
            }
            vm::jit::ic::MethodICEntry gone;
            gone.shape = classes[0].get();
            vm::jit::ic::FieldInlineCache fields;
            if (methods.addEntry(gone) || fields.addEntry(gone.shape, 0) || fields.entryCount != 0)
                throw std::runtime_error("an unloaded class should not be cached");
        }
    }

    void LibraryTestSuite::setupOldObjectTests()
    {
        addInterpreterCallbackTest("MYT-745 Objects of an unloaded library (exe)", "",
            [](ScriptInterpreter& interp) { checkOldObjects(interp, Start::Exe); });
        addInterpreterCallbackTest("MYT-745 Objects of an unloaded library (.mtc)", "",
            [](ScriptInterpreter& interp) { checkOldObjects(interp, Start::Script); });
        addInterpreterCallbackTest("MYT-745 Reflection, equality and waiting calls on old objects", "", checkOtherUses);
        addInterpreterCallbackTest("MYT-745 Collections and boxes of an unloaded library", "", checkOldCollections);
        addInterpreterCallbackTest("MYT-745 Native code keeps an object of an unloaded library", "", checkHostCalls);
        addInterpreterCallbackTest("MYT-745 An object of a rebuilt program", "", checkRebuiltProgram);
        addInterpreterCallbackTest("MYT-745 Inline caches forget unloaded classes", "", checkCachesForget);
    }
}
