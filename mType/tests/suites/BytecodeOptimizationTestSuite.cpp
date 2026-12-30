#include "BytecodeOptimizationTestSuite.hpp"

#include "../../vm/bytecode/BytecodeProgram.hpp"
#include "../../vm/bytecode/OpCode.hpp"
#include "../../vm/optimization/BytecodeOptimizer.hpp"
#include "../../vm/optimization/BytecodeOptimizationConfig.hpp"
#include "../../vm/optimization/passes/LocalArrayFusionPass.hpp"
#include "../../vm/optimization/passes/PeepholeOptimizationPass.hpp"
#include "../../vm/optimization/base/BytecodeOptimizationContext.hpp"
#include "../../vm/compiler/BytecodeCompiler.hpp"
#include "../../environment/EnvironmentBuilder.hpp"
#include "../../lexer/Lexer.hpp"
#include "../../parser/Parser.hpp"
#include "../../services/ImportManager.hpp"
#include "../../services/OptimizationService.hpp"

#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>

namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptAPI;
    using vm::bytecode::OpCode;

    namespace
    {
        void require(bool cond, const std::string& msg)
        {
            if (!cond) throw std::runtime_error(msg);
        }

        void optimizePeephole(vm::bytecode::BytecodeProgram& program)
        {
            auto cfg = vm::optimization::BytecodeOptimizationConfig::noOptimization();
            cfg.setPeephole(true);
            vm::optimization::BytecodeOptimizer optimizer(cfg);
            optimizer.optimize(program);
        }

        void emitPushInt(vm::bytecode::BytecodeProgram& program, int64_t value)
        {
            const size_t index = program.getConstantPool().addInteger(value);
            program.emit(OpCode::PUSH_INT, static_cast<uint64_t>(index));
        }

        void emitPushFloat(vm::bytecode::BytecodeProgram& program, double value)
        {
            const size_t index = program.getConstantPool().addFloat(value);
            program.emit(OpCode::PUSH_FLOAT, static_cast<uint64_t>(index));
        }

        void requireSinglePushBool(const vm::bytecode::BytecodeProgram& program,
                                   bool expected,
                                   const std::string& context)
        {
            require(program.getInstructionCount() == 1,
                    context + ": expected one folded instruction");
            const auto& instr = program.getInstruction(0);
            require(instr.opcode == OpCode::PUSH_BOOL,
                    context + ": expected PUSH_BOOL");
            require(instr.operandCount == 1,
                    context + ": expected one inline bool operand");
            require(instr.inlineOperands[0] == (expected ? 1 : 0),
                    context + ": PUSH_BOOL operand must be inline 0/1");
        }

        void requireSinglePushInt(const vm::bytecode::BytecodeProgram& program,
                                  int64_t expected,
                                  const std::string& context)
        {
            require(program.getInstructionCount() == 1,
                    context + ": expected one folded instruction");
            const auto& instr = program.getInstruction(0);
            require(instr.opcode == OpCode::PUSH_INT,
                    context + ": expected PUSH_INT");
            require(instr.operandCount == 1,
                    context + ": expected one integer constant operand");
            int64_t actual = program.getConstantPool().getInteger(
                static_cast<size_t>(instr.inlineOperands[0]));
            require(actual == expected,
                    context + ": folded integer value mismatch");
        }

        // A source file through the whole compile pipeline (parse, imports,
        // AST optimizer, BytecodeCompiler, which runs the bytecode passes).
        vm::bytecode::BytecodeProgram compileFile(const std::string& path)
        {
            auto env = environment::EnvironmentBuilder().build();
            auto importManager = std::make_unique<services::ImportManager>();
            importManager->setCurrentFilePath(path);
            services::ImportManager* imports = importManager.get();
            lexer::Lexer lex(path);
            parser::Parser parser(lex, std::move(importManager));
            auto ast = parser.parseProgram();
            env->setImportManager(imports);
            imports->resolveAllImports(ast.get());
            services::OptimizationService optimizer;
            ast = optimizer.applyOptimizations(std::move(ast), env);
            vm::compiler::BytecodeCompiler compiler(env, true);
            return compiler.compile(ast.get());
        }

        constexpr uint64_t kArrayLocal = 3;

        // A function `f` that is LOAD_LOCAL kArrayLocal, ARRAY_LENGTH.
        vm::bytecode::BytecodeProgram localArrayLengthProgram()
        {
            vm::bytecode::BytecodeProgram program;
            program.emit(OpCode::LOAD_LOCAL, kArrayLocal);
            program.emit(OpCode::ARRAY_LENGTH);
            vm::bytecode::BytecodeProgram::FunctionMetadata meta;
            meta.name = "f";
            meta.startOffset = 0;
            meta.instructionCount = 2;
            program.registerFunction("f", meta);
            return program;
        }

        // The function registered as `name` (or as a mangled
        // `name/<signature>`; a function is registered under several keys).
        const vm::bytecode::BytecodeProgram::FunctionMetadata& functionNamed(
            const vm::bytecode::BytecodeProgram& program, const std::string& name)
        {
            const vm::bytecode::BytecodeProgram::FunctionMetadata* found = nullptr;
            for (const auto& [key, meta] : program.getFunctions())
            {
                if (key == name || key.rfind(name + "/", 0) == 0)
                {
                    require(found == nullptr || found->startOffset == meta.startOffset,
                            "two functions registered as " + name);
                    found = &meta;
                }
            }
            require(found != nullptr, "no function registered as " + name);
            return *found;
        }

        std::vector<OpCode> functionOpcodes(const vm::bytecode::BytecodeProgram& program,
                                            const std::string& name)
        {
            const auto& meta = functionNamed(program, name);
            std::vector<OpCode> ops;
            for (size_t i = 0; i < meta.instructionCount; ++i)
            {
                ops.push_back(program.getInstruction(meta.startOffset + i).opcode);
            }
            return ops;
        }

        // Every `op` of the function has `expected` operands, and there is one.
        void requireOperandCounts(const vm::bytecode::BytecodeProgram& program,
                                  const std::string& name, OpCode op, size_t expected)
        {
            const auto& meta = functionNamed(program, name);
            bool seen = false;
            for (size_t i = 0; i < meta.instructionCount; ++i)
            {
                const auto& instr = program.getInstruction(meta.startOffset + i);
                if (instr.opcode != op) continue;
                seen = true;
                require(instr.operandCount == expected,
                        name + ": expected " + std::to_string(expected) + " operands, got "
                        + std::to_string(instr.operandCount));
            }
            require(seen, name + ": no array creation found");
        }

        bool contains(const std::vector<OpCode>& ops, OpCode op)
        {
            for (OpCode o : ops)
            {
                if (o == op) return true;
            }
            return false;
        }

        // MYT-754: `text` is in none of the program's functions.
        void requireNoText(const vm::bytecode::BytecodeProgram& program, const std::string& text)
        {
            for (const auto& [key, meta] : program.getFunctions())
            {
                for (size_t i = 0; i < meta.instructionCount; ++i)
                {
                    const auto& instr = program.getInstruction(meta.startOffset + i);
                    if (instr.opcode != OpCode::PUSH_STRING) continue;
                    const auto constant = static_cast<uint32_t>(instr.inlineOperands[0]);
                    require(program.getConstantPool().getString(constant) != text, key + " contains " + text);
                }
            }
        }

        // MYT-754: the same instructions, constants, handlers, functions and lines.
        void requireSameProgram(const vm::bytecode::BytecodeProgram& program, const vm::bytecode::BytecodeProgram& twin)
        {
            require(program.getInstructionCount() == twin.getInstructionCount(), "the instruction counts differ");
            for (size_t i = 0; i < program.getInstructionCount(); ++i)
            {
                const auto& one = program.getInstruction(i);
                const auto& other = twin.getInstruction(i);
                const auto* line = program.getSourceLocation(i);
                const auto* otherLine = twin.getSourceLocation(i);
                bool same = one.opcode == other.opcode && one.operandCount == other.operandCount &&
                            (line ? line->line : 0) == (otherLine ? otherLine->line : 0);
                for (size_t k = 0; same && k < one.numOperands(); ++k)
                {
                    same = one.operandAt(k) == other.operandAt(k);
                }
                require(same, "instruction " + std::to_string(i) + " differs");
            }
            const auto& pool = program.getConstantPool();
            const auto& twinPool = twin.getConstantPool();
            require(pool.integers == twinPool.integers && pool.floats == twinPool.floats &&
                        pool.strings == twinPool.strings && pool.stringIndexMap == twinPool.stringIndexMap,
                    "the constants differ");
            require(program.getFunctions().size() == twin.getFunctions().size(), "the function counts differ");
            for (const auto& [name, meta] : program.getFunctions())
            {
                const auto* other = twin.getFunction(name);
                require(other && meta.startOffset == other->startOffset && meta.localCount == other->localCount &&
                            meta.exceptionTable.size() == other->exceptionTable.size(),
                        name + " differs");
            }
            require(program.getGlobalVariables().size() == twin.getGlobalVariables().size(), "the globals differ");
        }

        // MYT-754: the literals of `name` stand on both sides of one variable,
        // so its texts are constants or have three parts. Only `sums` texts are
        // an ADD: a sum of numbers in front (`1 + 2 + "x"`) is no literal.
        void requireJoinedLiterals(const vm::bytecode::BytecodeProgram& program, const std::string& name,
                                   size_t sums)
        {
            const auto& meta = functionNamed(program, name);
            size_t builds = 0;
            size_t adds = 0;
            for (size_t i = 0; i < meta.instructionCount; ++i)
            {
                const auto& instr = program.getInstruction(meta.startOffset + i);
                if (instr.opcode == OpCode::ADD) ++adds;
                if (instr.opcode != OpCode::STRING_BUILD) continue;
                ++builds;
                require(instr.inlineOperands[0] == 3, name + ": neighbouring literals should be joined");
            }
            require(builds == 1, name + ": expected one text with a variable");
            require(adds == sums, name + ": expected " + std::to_string(sums) + " ADD, got " + std::to_string(adds));
        }
    }

    void BytecodeOptimizationTestSuite::setupTests()
    {
        // LocalArrayFusionPass runs per function, so the hand-built program
        // needs a registered one.
        addCallbackTest("LocalArrayFusion rewrites LOAD_LOCAL+ARRAY_LENGTH to ARRAY_LENGTH_LOCAL",
            "",
            [](ScriptAPI&) {
                auto program = localArrayLengthProgram();
                vm::optimization::BytecodeOptimizationConfig cfg =
                    vm::optimization::BytecodeOptimizationConfig::noOptimization();
                cfg.setLocalArrayFusion(true);
                vm::optimization::base::BytecodeOptimizationContext ctx(cfg);

                vm::optimization::passes::LocalArrayFusionPass pass;
                pass.optimize(program, ctx);

                require(program.getInstruction(0).opcode == OpCode::NOP,
                    "LOAD_LOCAL should be rewritten to NOP");
                require(program.getInstruction(1).opcode == OpCode::ARRAY_LENGTH_LOCAL,
                    "ARRAY_LENGTH should be rewritten to ARRAY_LENGTH_LOCAL");
                require(program.getInstruction(1).inlineOperands[0] == kArrayLocal,
                    "ARRAY_LENGTH_LOCAL should name the loaded local");
                require(pass.getTransformationCount() == 1,
                    "exactly one transformation should be recorded");
            });

        // MYT-729: the ARRAY_GET_ALIAS hint is gone; an element stored into a
        // local is a plain ARRAY_GET.
        addCallbackTest("LocalArrayFusion leaves ARRAY_GET+STORE_LOCAL alone",
            "",
            [](ScriptAPI&) {
                vm::bytecode::BytecodeProgram program;
                program.emit(OpCode::ARRAY_GET);
                program.emit(OpCode::STORE_LOCAL, 0);

                vm::optimization::BytecodeOptimizationConfig cfg =
                    vm::optimization::BytecodeOptimizationConfig::noOptimization();
                cfg.setLocalArrayFusion(true);
                vm::optimization::base::BytecodeOptimizationContext ctx(cfg);

                vm::optimization::passes::LocalArrayFusionPass pass;
                pass.optimize(program, ctx);

                require(program.getInstruction(0).opcode == OpCode::ARRAY_GET,
                    "ARRAY_GET should remain ARRAY_GET");
                require(program.getInstruction(1).opcode == OpCode::STORE_LOCAL,
                    "STORE_LOCAL should be unchanged");
                require(pass.getTransformationCount() == 0,
                    "no transformations should be recorded");
            });

        // MYT-729: no plain-storage mark on any object array.
        addCallbackTest("MYT-729 array creation has no storage operand",
            "",
            [](ScriptAPI&) {
                const auto program = compileFile("mType/tests/testFiles/arrays/pass/myt729ArrayCreationOperands.mt");
                // The second operand of `new T[n]` marks the type parameter.
                requireOperandCounts(program, "Maker::one", OpCode::NEW_ARRAY, 2);
                requireOperandCounts(program, "Maker::cells", OpCode::NEW_ARRAY, 1);
                requireOperandCounts(program, "Maker::grid", OpCode::NEW_ARRAY_MULTI, 3);
                requireOperandCounts(program, "literal", OpCode::NEW_ARRAY, 1);
            });

        // MYT-627: `.length` is decided by the receiver's static type. An
        // int[] parameter still fuses to ARRAY_LENGTH_LOCAL; `this.length` on a
        // class with a `length` field reads the field.
        addCallbackTest("MYT-627 .length opcodes follow the receiver type",
            "",
            [](ScriptAPI&) {
                const auto program = compileFile("mType/tests/testFiles/arrays/pass/myt627LengthOpcodes.mt");

                const auto arrayLen = functionOpcodes(program, "arrayLen");
                require(contains(arrayLen, OpCode::ARRAY_LENGTH_LOCAL),
                        "arrayLen: a.length on an int[] parameter should fuse to ARRAY_LENGTH_LOCAL");

                const auto size = functionOpcodes(program, "Rope::size");
                require(!contains(size, OpCode::ARRAY_LENGTH) && !contains(size, OpCode::ARRAY_LENGTH_LOCAL),
                        "Rope::size: this.length must not compile as an array length");
                require(contains(size, OpCode::GET_FIELD) || contains(size, OpCode::GET_FIELD_TYPED),
                        "Rope::size: this.length should read the field");
            });

        addCallbackTest("MYT-754 literals of a text are joined in every body", "", [](ScriptAPI&) {
            const auto program = compileFile("mType/tests/testFiles/controlFlow/pass/constantTextInBodies.mt");
            requireJoinedLiterals(program, "inSwitch", 1);
            requireJoinedLiterals(program, "Label::<init>", 0);
        });

        addCallbackTest("MYT-754 dead code is removed in every body", "", [](ScriptAPI&) {
            requireNoText(compileFile("mType/tests/testFiles/controlFlow/pass/deadCodeInBodies.mt"), "never");
        });

        addCallbackTest("MYT-754 what never runs leaves nothing in the program", "", [](ScriptAPI&) {
            const std::string file = "mType/tests/testFiles/controlFlow/pass/unreachableCode";
            requireSameProgram(compileFile(file + ".mt"), compileFile(file + "Twin.mt"));
        });

        // BytecodeOptimizer · pipeline gating
        //
        // Constructed with noOptimization(), the optimizer registers zero
        // passes. The pipeline runs cleanly on any program and the result
        // metrics show zero pass metrics.
        addCallbackTest("BytecodeOptimizer with noOptimization runs zero passes",
            "",
            [](ScriptAPI&) {
                vm::bytecode::BytecodeProgram program;
                program.emit(OpCode::PUSH_NULL);
                program.emit(OpCode::HALT);

                vm::optimization::BytecodeOptimizer optimizer(
                    vm::optimization::BytecodeOptimizationConfig::noOptimization());
                auto result = optimizer.optimize(program);

                require(result.getPassMetrics().empty(),
                    "no passes should run when every flag is disabled");
                require(program.getInstructionCount() == 2,
                    "program should be unchanged");
                require(program.getInstruction(0).opcode == OpCode::PUSH_NULL,
                    "first instruction preserved");
            });

        // BytecodeOptimizer · selective enable
        //
        // Enable just LocalArrayFusion via the config and confirm only
        // that pass appears in the result metrics.
        addCallbackTest("BytecodeOptimizer with only LocalArrayFusion enabled runs one pass",
            "",
            [](ScriptAPI&) {
                auto program = localArrayLengthProgram();

                auto cfg = vm::optimization::BytecodeOptimizationConfig::noOptimization();
                cfg.setLocalArrayFusion(true);
                vm::optimization::BytecodeOptimizer optimizer(cfg);
                auto result = optimizer.optimize(program);

                require(result.getPassMetrics().size() == 1,
                    "exactly one pass metric expected");
                require(result.getPassMetrics()[0].passName == "LocalArrayFusion",
                    "the one metric should be LocalArrayFusion");
                require(program.getInstruction(1).opcode == OpCode::ARRAY_LENGTH_LOCAL,
                    "the gated pass should still rewrite the instruction");
            });

        // Peephole ConstantFoldingPattern · bool operand convention (MYT-386)
        //
        // PUSH_BOOL is an inline-immediate opcode: operand 0 means false,
        // operand 1 means true. It must not carry an integer constant-pool
        // index, or folded false conditions can become truthy at runtime.
        addCallbackTest("Peephole folds false int comparison to inline PUSH_BOOL 0",
            "",
            [](ScriptAPI&) {
                vm::bytecode::BytecodeProgram program;
                emitPushInt(program, 1);
                emitPushInt(program, 2);
                program.emit(OpCode::EQ_INT);

                optimizePeephole(program);

                requireSinglePushBool(program, false, "false int comparison");
            });

        addCallbackTest("Peephole folds true int comparison to inline PUSH_BOOL 1",
            "",
            [](ScriptAPI&) {
                vm::bytecode::BytecodeProgram program;
                emitPushInt(program, 1);
                emitPushInt(program, 1);
                program.emit(OpCode::EQ_INT);

                optimizePeephole(program);

                requireSinglePushBool(program, true, "true int comparison");
            });

        addCallbackTest("Peephole folds boolean NOT to inline PUSH_BOOL",
            "",
            [](ScriptAPI&) {
                vm::bytecode::BytecodeProgram program;
                program.emit(OpCode::PUSH_BOOL, 1);
                program.emit(OpCode::NOT);

                optimizePeephole(program);

                requireSinglePushBool(program, false, "boolean NOT");
            });

        addCallbackTest("Peephole folds boolean OR to inline PUSH_BOOL",
            "",
            [](ScriptAPI&) {
                vm::bytecode::BytecodeProgram program;
                program.emit(OpCode::PUSH_BOOL, 0);
                program.emit(OpCode::PUSH_BOOL, 0);
                program.emit(OpCode::OR);

                optimizePeephole(program);

                requireSinglePushBool(program, false, "boolean OR");
            });

        addCallbackTest("Peephole folds INT64_MIN divided by -1 without host UB",
            "",
            [](ScriptAPI&) {
                vm::bytecode::BytecodeProgram program;
                emitPushInt(program, std::numeric_limits<int64_t>::min());
                emitPushInt(program, -1);
                program.emit(OpCode::DIV_INT);

                optimizePeephole(program);

                requireSinglePushInt(program, std::numeric_limits<int64_t>::min(),
                    "INT64_MIN / -1");
            });

        addCallbackTest("Peephole folds INT64_MIN modulo -1 without host UB",
            "",
            [](ScriptAPI&) {
                vm::bytecode::BytecodeProgram program;
                emitPushInt(program, std::numeric_limits<int64_t>::min());
                emitPushInt(program, -1);
                program.emit(OpCode::MOD);

                optimizePeephole(program);

                requireSinglePushInt(program, 0, "INT64_MIN % -1");
            });

        addCallbackTest("MYT-755 Peephole leaves a division by zero to the run time",
            "",
            [](ScriptAPI&) {
                for (const auto op : {OpCode::DIV_INT, OpCode::MOD})
                {
                    vm::bytecode::BytecodeProgram program;
                    emitPushInt(program, 5);
                    emitPushInt(program, 0);
                    program.emit(op);
                    optimizePeephole(program);
                    require(program.getInstructionCount() == 3, "5 / 0 and 5 % 0 stay as written");
                }
                for (const auto op : {OpCode::DIV_FLOAT, OpCode::MOD})
                {
                    vm::bytecode::BytecodeProgram program;
                    emitPushFloat(program, 5.5);
                    emitPushFloat(program, 0.0);
                    program.emit(op);
                    optimizePeephole(program);
                    require(program.getInstructionCount() == 3, "5.5 / 0.0 and 5.5 % 0.0 stay as written");
                }
            });

        addCallbackTest("MYT-755 Peephole folds a float modulo",
            "",
            [](ScriptAPI&) {
                vm::bytecode::BytecodeProgram program;
                emitPushFloat(program, -5.5);
                emitPushFloat(program, 2.0);
                program.emit(OpCode::MOD);

                optimizePeephole(program);

                require(program.getInstructionCount() == 1, "-5.5 % 2.0: expected one folded instruction");
                const auto& instr = program.getInstruction(0);
                require(instr.opcode == OpCode::PUSH_FLOAT, "-5.5 % 2.0: expected PUSH_FLOAT");
                require(program.getConstantPool().getFloat(static_cast<size_t>(instr.inlineOperands[0])) == -1.5,
                        "-5.5 % 2.0 is -1.5");
            });

        addCallbackTest("Peephole does not fold invalid boolean NEG",
            "",
            [](ScriptAPI&) {
                vm::bytecode::BytecodeProgram program;
                program.emit(OpCode::PUSH_BOOL, 1);
                program.emit(OpCode::NEG);

                optimizePeephole(program);

                require(program.getInstructionCount() == 2,
                    "PUSH_BOOL + NEG should not be folded");
                require(program.getInstruction(0).opcode == OpCode::PUSH_BOOL,
                    "first instruction should remain PUSH_BOOL");
                require(program.getInstruction(0).inlineOperands[0] == 1,
                    "PUSH_BOOL operand should remain unchanged");
                require(program.getInstruction(1).opcode == OpCode::NEG,
                    "second instruction should remain NEG");
            });
    }
}
