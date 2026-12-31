#include "LibraryTestSuite.hpp"
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "../testFramework/TestTempDir.hpp"
#include "../../project/mtclib/MtcLibSerializer.hpp"
#include "../../services/ScriptAPI.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../vm/bytecode/BytecodeProgram.hpp"
#include "../../vm/bytecode/SealedBlock.hpp"

// MYT-739: a .mtc or .mtcLib that was cut or changed ends in one error when it
// is loaded (it ran, and crashed or did not end), and so does one whose
// checksum is right but whose indices, targets or tables are not.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;
    namespace fs = std::filesystem;

    namespace
    {
        using vm::bytecode::BytecodeProgram;
        using vm::bytecode::OpCode;
        using vm::bytecode::SealedBlock;
        using project::mtclib::MtcLibProgram;
        using project::mtclib::MtcLibSerializer;

        // Something for each table of the format, and for each kind of operand.
        constexpr const char* SOURCE = R"mt(
annotation Label { string text = "none"; int[] sizes = [1, 2]; }

interface Shape<T> {
    function area(): int;
    function same(T other): bool;
}

@Label(text = "a box", sizes = [3, 4])
class Rect implements Shape<Rect> {
    public static int made = 3;
    private final int w;
    private final int h;
    public constructor(int w, int h) { this.w = w; this.h = h; }
    public function area(): int { return this.w * this.h; }
    public function same(Rect other): bool { return this.area() == other.area(); }
    public static function <T> first(T[] values): T { return values[0]; }
}

value class Point {
    public int x;
    public constructor(int x) { this.x = x; }
}

interface Step { function go(int n): int; }

function name(string kind): int {
    switch (kind) {
        case "one": return 1;
        case "two": return 2;
        case "three": return 3;
        default: return 0;
    }
}

function guarded(int n): int {
    int seen = 0;
    try {
        if (n > 1) { return n; }
        seen = seen + 1;
    } finally {
        seen = seen + 10;
    }
    return seen;
}

function total(int n): int {
    int sum = 0;
    for (int i = 0; i < n; i++) {
        int[][] grid = new int[2][3];
        grid[1][2] = i;
        sum = sum + grid[1][2];
    }
    int add = 4;
    Step step = k -> k + add;
    Rect[] rects = [new Rect(2, 3), new Rect(1, 6)];
    if (Rect::first<Rect>(rects).same(rects[1])) { sum = sum + step.go(sum); }
    Point p = new Point(5);
    return sum + p.x + name("two") + guarded(1) + Rect::made;
}

float half = 0.5;
string text = "sum " + total(10) + " half " + half;
print(text);
)mt";

        void require(bool cond, const std::string& msg)
        {
            if (!cond) throw std::runtime_error(msg);
        }

        bool has(const std::string& text, const char* part)
        {
            return text.find(part) != std::string::npos;
        }

        std::string compiledSource()
        {
            const fs::path dir = tests::testFramework::TestTempDir::path() / "damaged_files";
            fs::create_directories(dir);
            const std::string source = (dir / "source.mt").string();
            const std::string compiled = (dir / "source.mtc").string();
            std::ofstream(source, std::ios::binary) << SOURCE;
            ScriptInterpreter compiler;
            compiler.compileToFile(source, compiled);
            std::ostringstream bytes;
            bytes << std::ifstream(compiled, std::ios::binary).rdbuf();
            std::error_code ignored;
            fs::remove_all(dir, ignored);
            return bytes.str();
        }

        std::string libraryBytes()
        {
            MtcLibProgram library;
            library.metadata = {"shapes", "1.2.0", "0.2.0", 77};
            library.dependencies.push_back({"base", "^1.0.0"});
            library.exports.push_back({});
            library.exports.back().name = "Rect";
            library.imports.push_back({});
            library.imports.back().name = "Base";
            std::istringstream program(compiledSource());
            library.bytecodeProgram = BytecodeProgram::deserialize(program);
            library.bytecodeProgram.setLibraries({{"base", "1.0.0", 98}, {"other", "2.1.0", 99}});
            std::ostringstream bytes;
            MtcLibSerializer::serialize(library, bytes);
            return bytes.str();
        }

        // What loading the bytes ends in; empty when they load.
        std::string loadError(const std::string& bytes, bool library)
        {
            std::istringstream in(bytes);
            try
            {
                if (library) MtcLibSerializer::deserialize(in);
                else BytecodeProgram::deserialize(in);
            }
            catch (const std::runtime_error& e)
            {
                return e.what();
            }
            return "";
        }

        bool isClear(const std::string& error)
        {
            return has(error, "is damaged or incomplete") || has(error, "bad magic number") ||
                   has(error, "does not match the interpreter");
        }

        void requireCutsReported(const std::string& bytes, bool library)
        {
            require(loadError(bytes, library).empty(), "the whole file loads: " + loadError(bytes, library));
            for (size_t size = 0; size < bytes.size(); size += 7)
            {
                const std::string error = loadError(bytes.substr(0, size), library);
                require(isClear(error), "cut after " + std::to_string(size) + " bytes: '" + error + "'");
            }
        }

        void requireChangesReported(const std::string& bytes, bool library)
        {
            std::mt19937 random(739);
            for (size_t at = 0; at < bytes.size(); ++at)
            {
                std::string changed = bytes;
                changed[at] = static_cast<char>(changed[at] ^ (1 + random() % 255));
                const std::string error = loadError(changed, library);
                require(isClear(error), "byte " + std::to_string(at) + " changed: '" + error + "'");
            }
        }

        // A block of the file: 8 bytes with its size, 8 with its checksum, and it.
        struct Block
        {
            size_t start;
            size_t size;
        };

        Block blockAt(const std::string& bytes, size_t head)
        {
            uint64_t size = 0;
            std::memcpy(&size, bytes.data() + head, sizeof(size));
            return {head + 16, static_cast<size_t>(size)};
        }

        // Changes a few bytes of the block as the writer could have written
        // them: with the checksum they have.
        std::string changedAndSealed(std::string bytes, const Block& block, std::mt19937& random)
        {
            for (int left = 1 + static_cast<int>(random() % 3); left > 0; --left)
            {
                char& byte = bytes[block.start + random() % block.size];
                byte = static_cast<char>(random() % 2 ? byte ^ (1 << random() % 8) : random());
            }
            const uint64_t sum = SealedBlock::checksum(std::string_view(bytes).substr(block.start, block.size));
            std::memcpy(&bytes[block.start - sizeof(sum)], &sum, sizeof(sum));
            return bytes;
        }

        // Whether it loads depends on the byte; that it ends in an error or a
        // program is what is tested.
        void requireLoadEnds(const std::string& bytes, const Block& block, bool library, int times)
        {
            std::mt19937 random(740);
            int reported = 0;
            for (int i = 0; i < times; ++i)
            {
                const std::string error = loadError(changedAndSealed(bytes, block, random), library);
                require(error.empty() || isClear(error), "change " + std::to_string(i) + ": '" + error + "'");
                reported += error.empty() ? 0 : 1;
            }
            require(reported > times / 4, "only " + std::to_string(reported) + " changes were found");
        }

        BytecodeProgram::FunctionMetadata function(const std::string& name, size_t start, size_t count,
                                                   size_t locals = 0)
        {
            BytecodeProgram::FunctionMetadata data;
            data.name = name;
            data.mangledName = name;
            data.startOffset = start;
            data.instructionCount = count;
            data.localCount = locals;
            data.returnType = "void";
            return data;
        }

        // What loading a program of eight instructions ends in, the last four
        // in the function "f" with two slots, that `damage` changed.
        std::string errorWith(const std::function<void(BytecodeProgram&)>& damage)
        {
            BytecodeProgram program;
            auto& constants = program.getConstantPool();
            constants.addInteger(1);
            constants.addString("f");
            for (int i = 0; i < 8; ++i) program.emit(i == 3 ? OpCode::HALT : i == 7 ? OpCode::RETURN : OpCode::NOP);
            program.registerFunction("f", function("f", 4, 4, 2));
            damage(program);
            std::ostringstream bytes;
            program.serialize(bytes);
            return loadError(bytes.str(), false);
        }

        void requireRejected(const std::string& what, const char* expected,
                             const std::function<void(BytecodeProgram&)>& damage)
        {
            const std::string error = errorWith(damage);
            require(has(error, "is damaged or incomplete") && has(error, expected),
                    what + ": expected '" + expected + "', got '" + error + "'");
        }

        void put(BytecodeProgram& program, size_t ip, OpCode opcode, std::vector<uint64_t> operands)
        {
            program.getMutableInstruction(ip) = BytecodeProgram::Instruction(opcode, std::move(operands));
        }
    }

    void LibraryTestSuite::setupDamagedFileTests()
    {
        addCallbackTest("MYT-739 a cut .mtc is reported", "",
            [](ScriptAPI&) { requireCutsReported(compiledSource(), false); });
        addCallbackTest("MYT-739 a changed byte of a .mtc is reported", "",
            [](ScriptAPI&) { requireChangesReported(compiledSource(), false); });
        addCallbackTest("MYT-739 a cut .mtcLib is reported", "",
            [](ScriptAPI&) { requireCutsReported(libraryBytes(), true); });
        addCallbackTest("MYT-739 a changed byte of a .mtcLib is reported", "",
            [](ScriptAPI&) { requireChangesReported(libraryBytes(), true); });

        // Magic (4) and format version (4); magic (6) and container version (2).
        addCallbackTest("MYT-739 a .mtc written wrong loads or is reported", "",
            [](ScriptAPI&) {
                const std::string bytes = compiledSource();
                requireLoadEnds(bytes, blockAt(bytes, 8), false, 4000);
            });
        addCallbackTest("MYT-739 a .mtcLib written wrong loads or is reported", "",
            [](ScriptAPI&) {
                const std::string bytes = libraryBytes();
                const Block tables = blockAt(bytes, 8);
                requireLoadEnds(bytes, tables, true, 500);
                requireLoadEnds(bytes, blockAt(bytes, tables.start + tables.size + 8), true, 1000);
            });

        addCallbackTest("MYT-739 an operand that is no index is reported", "",
            [](ScriptAPI&) {
                requireRejected("a constant", "uses the constant 9 of 1",
                                [](BytecodeProgram& p) { put(p, 0, OpCode::PUSH_INT, {9}); });
                requireRejected("a name", "uses the constant 1 of 1",
                                [](BytecodeProgram& p) { put(p, 1, OpCode::LOAD_VAR, {1}); });
                requireRejected("a slot", "uses the variable 2 of 2",
                                [](BytecodeProgram& p) { put(p, 5, OpCode::LOAD_LOCAL, {2}); });
                requireRejected("a slot outside of functions", "uses the variable 0 of 0",
                                [](BytecodeProgram& p) { put(p, 1, OpCode::LOAD_LOCAL, {0}); });
                requireRejected("a jump out of the program", "goes to 9, outside",
                                [](BytecodeProgram& p) { put(p, 4, OpCode::JUMP, {9}); });
                requireRejected("a jump into a function", "goes to 5, outside",
                                [](BytecodeProgram& p) { put(p, 0, OpCode::JUMP, {5}); });
                requireRejected("a case", "goes to 1, outside",
                                [](BytecodeProgram& p) { put(p, 5, OpCode::SWITCH_STRING, {6, 1, 0, 1}); });
                requireRejected("a function", "calls a function that is not there",
                                [](BytecodeProgram& p) { put(p, 2, OpCode::CALL_FAST, {1, 0}); });
                requireRejected("arguments", "takes 3 values",
                                [](BytecodeProgram& p) { put(p, 2, OpCode::CALL, {0, 3}); });
                requireRejected("too few operands", "has 1 operands",
                                [](BytecodeProgram& p) { put(p, 2, OpCode::CALL, {0}); });
                requireRejected("a lambda", "has no function",
                                [](BytecodeProgram& p) { put(p, 2, OpCode::LAMBDA, {5, 0, 0, 0, 0}); });
                requireRejected("a lambda's interface", "is for an interface that is not listed",
                                [](BytecodeProgram& p) { put(p, 2, OpCode::LAMBDA, {4, 0, 0, 1, 0}); });
            });

        // MYT-699: compilers before it let every method await.
        addCallbackTest("MYT-699 an await in a function that is not async is reported", "",
            [](ScriptAPI&) {
                requireRejected("a plain function", "instruction 5 (AWAIT) is in a function that is not async",
                                [](BytecodeProgram& p) { put(p, 5, OpCode::AWAIT, {}); });
                const std::string topLevel = errorWith([](BytecodeProgram& p) { put(p, 1, OpCode::AWAIT, {}); });
                require(topLevel.empty(), "the top level may await: '" + topLevel + "'");
                const std::string async = errorWith([](BytecodeProgram& p) {
                    put(p, 5, OpCode::AWAIT, {});
                    auto data = function("f", 4, 4, 2);
                    data.isAsync = true;
                    p.registerFunction("f", data);
                });
                require(async.empty(), "an async function may await: '" + async + "'");
            });

        addCallbackTest("MYT-739 a table that does not fit is reported", "",
            [](ScriptAPI&) {
                using Handler = vm::bytecode::ExceptionTableEntry;
                requireRejected("a function", "ends after the last instruction", [](BytecodeProgram& p) {
                    p.registerFunction("g", function("g", SIZE_MAX, 2));
                });
                requireRejected("two functions", "two of its functions overlap", [](BytecodeProgram& p) {
                    p.registerFunction("g", function("g", 2, 4));
                });
                requireRejected("slots", "too many parameters or variables", [](BytecodeProgram& p) {
                    p.registerFunction("g", function("g", 0, 1, 1'000'000));
                });
                requireRejected("a handler", "outside of its function", [](BytecodeProgram& p) {
                    auto f = function("f", 4, 4, 2);
                    f.exceptionTable.addEntry(Handler(4, 6, 1, SIZE_MAX, "", 0));
                    p.registerFunction("f", f);
                });
                requireRejected("a static initializer", "has no function 'g'",
                                [](BytecodeProgram& p) { p.addStaticInitializerFunction("g"); });
                requireRejected("the libraries", "it cannot have 2000 libraries",
                                [](BytecodeProgram& p) { p.setLibraries(std::vector<vm::bytecode::LibraryReference>(2000)); });
                requireRejected("the start", "starts after its last instruction",
                                [](BytecodeProgram& p) { p.setEntryPoint(9); });
                requireRejected("a function's bounds", "declaration of 'g' does not fit", [](BytecodeProgram& p) {
                    auto g = function("g", 0, 1);
                    g.genericTypeParameters = {"T", "U"};
                    g.genericTypeParameterBounds = {{"A"}};
                    p.registerFunction("g", g);
                });
                requireRejected("a constructor", "declaration of 'A::<init>' does not fit", [](BytecodeProgram& p) {
                    BytecodeProgram::ClassMetadata data{};
                    data.name = "A";
                    data.instanceFields.push_back({});
                    data.instanceFields.back().name = "x";
                    BytecodeProgram::ConstructorMetadata ctor{};
                    ctor.trivial = true;
                    ctor.trivialAssignments = {{"x", 0}};
                    data.constructors.push_back(ctor);
                    p.registerClass(data);
                });
            });
    }
}
