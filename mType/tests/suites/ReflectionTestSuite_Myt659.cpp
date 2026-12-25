#include "ReflectionTestSuite.hpp"
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>
#include "../../constants/StdlibContract.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/MethodDefinition.hpp"
#include "../../environment/registry/NativeRegistry.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../vm/bytecode/BytecodeProgram.hpp"
#include "../../vm/bytecode/OpCode.hpp"
#include "../../vm/compiler/types/ReflectForwarderIntrinsic.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-659: Method.invoke, Field.get / set and Constructor.newInstance compile
// to their natives (no wrapper frame). Every test runs with and without the JIT.
namespace tests::testSuite
{
    using namespace testFramework;
    using vm::bytecode::OpCode;
    using Program = vm::bytecode::BytecodeProgram;
    namespace reflect = constants::stdlib::reflect;

    namespace
    {
        void check(bool ok, const std::string& message)
        {
            if (!ok) throw std::runtime_error(message);
        }

        // The instructions of the function registered as `name` (or under a
        // mangled `name/<signature>` key; a function has several keys).
        std::vector<Program::Instruction> body(const Program& program, const std::string& name)
        {
            const Program::FunctionMetadata* found = nullptr;
            for (const auto& [key, meta] : program.getFunctions())
            {
                if (key == name || key.rfind(name + "/", 0) == 0)
                {
                    check(found == nullptr || found->startOffset == meta.startOffset,
                          "two functions registered as " + name);
                    found = &meta;
                }
            }
            check(found != nullptr, "no function registered as " + name);
            std::vector<Program::Instruction> instructions;
            for (size_t i = 0; i < found->instructionCount; ++i)
            {
                instructions.push_back(program.getInstruction(found->startOffset + i));
            }
            return instructions;
        }

        // "op(a, b) ..." with numeric opcodes (vm/bytecode/OpCode.hpp order),
        // for failure messages.
        std::string describe(const std::vector<Program::Instruction>& code)
        {
            std::string text;
            for (const auto& instr : code)
            {
                text += " " + std::to_string(static_cast<int>(instr.opcode)) + "(";
                for (size_t k = 0; k < instr.operandCount && k < 2; ++k)
                {
                    text += (k ? "," : "") + std::to_string(instr.inlineOperands[k]);
                }
                text += ")";
            }
            return text;
        }

        bool has(const std::vector<Program::Instruction>& code, OpCode op)
        {
            for (const auto& instr : code)
            {
                if (instr.opcode == op) return true;
            }
            return false;
        }

        // The index of the CALL of `native` with `argc` arguments in `code`.
        size_t findNativeCall(const Program& program, const std::vector<Program::Instruction>& code,
                              const std::string& native, size_t argc, const std::string& where)
        {
            for (size_t i = 0; i < code.size(); ++i)
            {
                if (code[i].opcode == OpCode::CALL &&
                    program.getConstantPool().getString(code[i].inlineOperands[0]) == native)
                {
                    check(code[i].inlineOperands[1] == argc,
                          where + ": CALL " + native + " has " + std::to_string(code[i].inlineOperands[1]) +
                          " argument(s), expected " + std::to_string(argc));
                    return i;
                }
            }
            throw std::runtime_error(where + ": no CALL " + native);
        }

        const Program& programOf(services::ScriptInterpreter& interp)
        {
            const Program* program = interp.getVM()->getProgram();
            check(program != nullptr, "the bootstrap left no program");
            return *program;
        }

        // A receiver typed Method / Field / Constructor calls the native with
        // the receiver and the arguments; other receivers keep CALL_METHOD.
        void checkBytecodeShape(services::ScriptInterpreter& interp)
        {
            const Program& program = programOf(interp);
            const struct { const char* function; const char* native; size_t argc; } natives[] = {
                { "viaMethod", "__reflect_methodInvoke", 3 },
                { "viaField", "__reflect_fieldGet", 2 },
                { "setField", "__reflect_fieldSet", 3 },
                { "viaConstructor", "__reflect_constructorNewInstance", 2 },
            };
            for (const auto& expected : natives)
            {
                const auto code = body(program, expected.function);
                findNativeCall(program, code, expected.native, expected.argc, expected.function);
                check(!has(code, OpCode::CALL_METHOD), std::string(expected.function) + " still has a CALL_METHOD");
            }
            // As a statement the native's result is popped, as the method's was.
            const auto setCode = body(program, "setField");
            const size_t setCall = findNativeCall(program, setCode, "__reflect_fieldSet", 3, "setField");
            check(setCall + 1 < setCode.size() && setCode[setCall + 1].opcode == OpCode::POP,
                  "setField: the statement f.set(...) does not pop the native's result");

            for (const char* function : { "viaInterface", "viaClassNewInstance" })
            {
                const auto code = body(program, function);
                check(has(code, OpCode::CALL_METHOD), std::string(function) + " lost its CALL_METHOD");
                check(!has(code, OpCode::CALL), std::string(function) + " calls a native directly");
            }
        }

        // Each FORWARDERS entry names a final method of lib/reflect whose body
        // only passes `this` and its parameters, in order, to the native: the
        // compiler skips that body, so it must not do anything else.
        void checkForwarderContract(services::ScriptInterpreter& interp)
        {
            const Program& program = programOf(interp);
            auto env = interp.getEnvironment();
            for (const auto& forwarder : reflect::FORWARDERS)
            {
                const std::string name = std::string(forwarder.className) + "::" + forwarder.method;
                auto classDef = env->findClass(forwarder.className);
                check(classDef != nullptr, name + ": no class " + forwarder.className);
                const auto declared = classDef->findInstanceMethodForCallNameCached(forwarder.method, forwarder.arity, *env);
                check(declared.method != nullptr,
                      name + "/" + std::to_string(forwarder.arity) + " is not declared (lib/reflect/Class.mt)");
                check(declared.definingClassName == forwarder.className, name + " is inherited, not declared");
                check(declared.method->isFinal(), name + " is not final (lib/reflect/Class.mt)");
                check(env->getNativeRegistry()->hasNativeFunction(forwarder.native),
                      name + ": native " + forwarder.native + " is not registered");
                check(vm::compiler::types::ReflectForwarderIntrinsic::match(*env, forwarder.className, forwarder.method,
                                                                           forwarder.method, forwarder.arity,
                                                                           false) == &forwarder,
                      name + ": the intrinsic does not match it");

                const auto code = body(program, name);
                // The profiler hook every function starts with, then the loads.
                size_t i = 0;
                while (i < code.size() && code[i].opcode == OpCode::PROFILE_ENTER)
                {
                    ++i;
                }
                for (size_t slot = 0; slot <= forwarder.arity; ++slot, ++i)
                {
                    check(i < code.size() && code[i].opcode == OpCode::LOAD_LOCAL && code[i].inlineOperands[0] == slot,
                          name + ": instruction " + std::to_string(i) + " is not LOAD_LOCAL " + std::to_string(slot) +
                          " (the body must only forward this and the parameters, in order):" + describe(code));
                }
                const size_t call = findNativeCall(program, code, forwarder.native, forwarder.arity + 1, name);
                check(call == i, name + ": the native call is not right after the parameters");
                for (size_t k = call + 1; k < code.size(); ++k)
                {
                    const OpCode op = code[k].opcode;
                    check(op == OpCode::RETURN_VALUE || op == OpCode::RETURN || op == OpCode::POP ||
                          op == OpCode::PUSH_NULL || op == OpCode::PROFILE_EXIT,
                          name + ": instruction " + std::to_string(k) + " after the native call does more than return:" +
                          describe(code));
                }
            }
        }
    }

    void ReflectionTestSuite::setupMyt659Tests()
    {
        // === MYT-659: the four wrappers compile to their natives ===
        addInterpreterCallbackTest("MYT-659 Bytecode Shape", passPath + "myt659BytecodeShape.mt", checkBytecodeShape);
        addInterpreterCallbackTest("MYT-659 Forwarder Contract", passPath + "myt659BytecodeShape.mt",
                                   checkForwarderContract);

        // === MYT-659: behaviour unchanged ===
        addOutputVerificationTest("MYT-659 Exceptions Unchanged", passPath + "myt659ExceptionsUnchanged.mt");
        addOutputVerificationTest("MYT-659 Null Receiver", passPath + "myt659NullReceiver.mt");
        addOutputVerificationTest("MYT-659 Safe Navigation", passPath + "myt659SafeNavigation.mt");
        addOutputVerificationTest("MYT-659 Array Literal Arguments", passPath + "myt659ArrayLiteralArgs.mt");
        addOutputVerificationTest("MYT-659 Field Set Loop", passPath + "myt659FieldSetLoop.mt");
        addOutputVerificationTest("MYT-659 User Class Named Method", passPath + "myt659UserClassNamedMethod.mt");
        addMtcRoundTripTest("MYT-659 Field Set Loop .mtc Round Trip", passPath + "myt659FieldSetLoop.mt");

        // === MYT-659: stack traces name the call site (AC3) ===
        addOutputVerificationTest("MYT-659 Stack Trace", passPath + "myt659StackTrace.mt");

        // === MYT-659: the target held by reference (AC6) ===
        addOutputVerificationTest("MYT-659 Bound Target Recursion", passPath + "myt659BoundTargetRecursion.mt");

        // === MYT-659: compile errors, as for the method call ===
        addTestFromFile("MYT-659 Override Final invoke", errorPath + "myt659OverrideFinalInvoke.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot override final method 'invoke' from class 'Method' in class 'MyMethod'");
        addTestFromFile("MYT-659 Override Final Field.get", errorPath + "myt659OverrideFinalFieldGet.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot override final method 'get' from class 'Field' in class 'MyField'");
        addTestFromFile("MYT-659 invoke Wrong Arity", errorPath + "myt659InvokeWrongArity.mt",
                        TestType::ERROR_EXPECTED, "Method 'invoke' expects 2 parameter(s) but got 1");
        addTestFromFile("MYT-659 invoke Int Argument Array", errorPath + "myt659InvokeIntArgs.mt",
                        TestType::ERROR_EXPECTED, "Method 'invoke' parameter 2 expects Object[] but got int");
        addTestFromFile("MYT-659 invoke Nullable Receiver", errorPath + "myt659InvokeNullableReceiver.mt",
                        TestType::ERROR_EXPECTED, "Cannot call method 'invoke' on nullable receiver");
    }
}
