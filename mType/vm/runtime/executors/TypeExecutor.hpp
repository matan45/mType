#pragma once
#include "../context/ExecutionContext.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../errors/RuntimeException.hpp"
#include "../../../value/StringPool.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../value/ValueObject.hpp"
#include <functional>
#include <optional>
#include <unordered_set>
#include <vector>

namespace runtimeTypes::klass
{
    class InterfaceDefinition;
}

namespace vm::runtime
{
    /**
     * Executes type-related opcodes
     * Handles INSTANCEOF, CAST
     * Performs runtime type checking, casting, and inheritance validation
     */
    class TypeExecutor
    {
    public:
        TypeExecutor(ExecutionContext& ctx,
                     std::shared_ptr<environment::Environment> env);
        ~TypeExecutor() = default;

        // Type operations
        // MYT-320: INSTANCEOF entries inlined (trivial — delegate to static
        // checkInstanceOfByName). CAST entries kept out-of-line — they need
        // NativeArray + multi-dim array reconstruction and run cold (one
        // call per cast site, not per dispatch).
        inline void handleInstanceof(const bytecode::BytecodeProgram::Instruction& instr) {
            const std::string& targetTypeName = context.program->getConstantPool().getString(instr.inlineOperands[0]);
            value::Value val = context.stackManager->pop();
            // Shared FFI entry point — same code path as ScriptAPI::isInstanceOf.
            bool result = checkInstanceOfByName(val, targetTypeName, environment);
            context.stackManager->push(result);
        }

        inline void handleInstanceofTypeParam(const bytecode::BytecodeProgram::Instruction& instr) {
            // The operand is a constant-pool string index holding a type that
            // names type parameters ("T", "Pair<T>").
            const std::string& typeText = context.program->getConstantPool().getString(instr.inlineOperands[0]);
            const value::Value val = context.stackManager->pop();
            context.stackManager->push(isInstanceOfBoundType(val, typeText));
        }

        void handleCast(const bytecode::BytecodeProgram::Instruction& instr);
        void handleCastTypeParam(const bytecode::BytecodeProgram::Instruction& instr);
        void handleCheckType(const bytecode::BytecodeProgram::Instruction& instr);

        // MYT-601: the cast behind CAST and CAST_TYPEPARAM, shared with the
        // JIT's jit_cast_typeparam. Returns the cast value or throws the same
        // ClassCastException / cast error as the interpreter.
        value::Value castValueToTypeName(const value::Value& val, const std::string& targetTypeName);

        // MYT-601: castValueToTypeName with the error location taken from
        // (program, instructionPointer) instead of the interpreter's current
        // instruction. Used by compiled code, which does not advance it.
        value::Value castValueAt(const value::Value& val,
                                 const std::string& targetTypeName,
                                 const bytecode::BytecodeProgram* program,
                                 size_t instructionPointer);

        // MYT-752: `val`, of a type the compiler could not tell, as the
        // primitive `typeName` ("int"): what CHECK_TYPE runs, in both tiers. An
        // int is an int already and an Int is unboxed; an int is widened to a
        // float, as in `float f = 1`. Any other value throws the
        // ClassCastException of a cast: nothing is converted. Null stays null
        // for an "int?".
        value::Value primitiveAt(const value::Value& val, const std::string& typeName,
                                 const bytecode::BytecodeProgram* program, size_t instructionPointer);

        // `val isClassOf typeText`, with the type parameters `typeText` names
        // bound: what INSTANCEOF_TYPEPARAM runs, in both tiers. A parameter of
        // a composite that is not bound stays unknown: only an object recorded
        // with that same unknown argument matches. An unbound bare parameter
        // throws.
        bool isInstanceOfBoundType(const value::Value& val, const std::string& typeText);

        // MYT-741: `(typeText) val` by the same reading: what CAST_TYPEPARAM
        // runs, in both tiers. A parameter that is not bound proves no
        // mismatch; alone it leaves the value as it is. The error location is
        // that of castValueAt.
        value::Value castToBoundType(const value::Value& val, const std::string& typeText,
                                     const bytecode::BytecodeProgram* program, size_t instructionPointer);

        // MYT-228: stage method/free-function generic type-parameter
        // bindings into ExecutionContext::pendingTypeArgs. The very next
        // pushCallFrame consumes-and-clears that slot into the new
        // CallFrame::typeArgBindings.
        void handleBindTypeArgs(const bytecode::BytecodeProgram::Instruction& instr);

        // ============================================================
        // Public FFI entry point (MYT-42)
        //
        // Shared between the bytecode INSTANCEOF op and ScriptAPI so
        // language-level `obj isClassOf X` and native-level
        // ScriptAPI::isInstanceOf(obj, "X") are literally the same code
        // path. Pure static — uses `env` only to resolve interface
        // lookups during hierarchy walks.
        // ============================================================
        static bool checkInstanceOfByName(
            const value::Value& val,
            const std::string& targetTypeName,
            const std::shared_ptr<environment::Environment>& env);

        // Reconstruct the full parameterized type name for a runtime receiver.
        // For a new Box<Int>(...) instance returns "Box<Int>"; falls back to
        // the raw class name if the instance has no declared generic
        // parameters OR if its bindings are incomplete (partial / erased).
        // Spelled like ast::GenericType::toString() (", " after commas);
        // subtype checks compare names without whitespace (MYT-610,
        // RuntimeSubtypeChecker). Public for reuse by the FFI (MYT-42).
        // MYT-208: takes a raw ObjectInstance* so callers can pass either a
        // shared_ptr's .get() (OBJECT) or a borrowed STACK_OBJECT pointer
        // without re-wrapping. The function does not extend lifetime.
        static std::string reconstructObjectFullType(
            const runtimeTypes::klass::ObjectInstance* obj);

        // MYT-281: reconstruct the full type name for a multi-dim array Value
        // (FlatMultiArray / SparseMultiArray). Returns e.g. "int[][]" for a
        // rank-2 INT-defaulted bridge. Returns an empty string when the value
        // is not a multi-dim array, has no rank, or its element default tag
        // can't be classified — callers fall back to a permissive pass-through
        // in that case to preserve the prior behavior on inputs the primitive
        // multi-dim path doesn't currently produce.
        static std::string reconstructMultiArrayTypeName(const value::Value& val);

        // The same for a value object ("Pair<Int, String>"). Public for
        // getClass() (MYT-547, reflection/core/ClassMirrors).
        static std::string reconstructValueObjectFullType(
            const std::shared_ptr<value::ValueObject>& obj);

    private:
        ExecutionContext& context;
        std::shared_ptr<environment::Environment> environment;

        // The type `typeText` ("T", "Pair<T>", "T[]") stands for in the running
        // function, as `new Pair<T>()` reads it. Only that function's frame
        // counts: a caller may have a T of its own. Null for a parameter that
        // is not bound; inside a composite it is left as written. The result
        // is `typeText`, a binding of the frame, or `storage`.
        const std::string* boundTypeName(const std::string& typeText, std::string& storage) const;

        // Helper methods for type checking — static so they can run
        // without an ExecutionContext (reused by the FFI entry point).
        static bool checkInstanceofPrimitive(const value::Value& val, const std::string& targetTypeName);
        static bool checkInstanceofObject(
            const value::Value& val,
            const std::string& targetTypeName,
            environment::Environment* env);

        // The class that a raw int, float, bool or string is an object of where
        // it stands in an Object or a T; null when the program has none.
        static const runtimeTypes::klass::ClassDefinition* boxOf(const value::Value& val,
                                                                  const environment::Environment* env);

        // Per-receiver-shape instanceof helpers, dispatched from
        // checkInstanceofObject.
        // Spacing aside: a source writes `Pair<A, B>[]`, an array records `Pair<A,B>`.
        static bool isSameArrayType(const std::string& arrayType, const std::string& targetType);
        static bool checkInstanceofArray(
            const value::Value& val,
            const std::string& targetTypeName);
        static bool checkInstanceofObjectInstance(
            const value::Value& val,
            const std::string& targetTypeName,
            environment::Environment* env);
        static bool checkInstanceofValueObject(
            const value::Value& val,
            const std::string& targetTypeName,
            environment::Environment* env);
        // Returns `val` (an ARRAY) cast to targetTypeName, or throws
        // ClassCastException. Shared by CAST and CAST_TYPEPARAM (MYT-600).
        value::Value castArrayValue(const value::Value& val, const std::string& targetTypeName);

        // Shared join helper used by both reconstruction paths.
        static std::string buildParameterizedName(
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
            const std::unordered_map<std::string, std::string>& bindings);

        // Helper methods for casting
        value::Value castToInt(const value::Value& val);
        value::Value castToFloat(const value::Value& val);
        value::Value castToBool(const value::Value& val);
        value::Value castToObject(const value::Value& val, const std::string& targetTypeName);
        value::Value castValueObject(const value::Value& val, const std::string& targetTypeName);
        // A value that is no object: a lambda, else an error.
        value::Value castLambda(const value::Value& val, const std::string& targetTypeName);

        // Convert value to string representation
        std::string valueToString(const value::Value& val);

        // MYT-611: `(int) v`, `(float) v`, `(bool) v`, `(string) v` on an
        // object: the primitive a matching box holds. Empty when the cast is
        // left to the conversions above (a primitive source).
        std::optional<value::Value> unboxForPrimitiveCast(const value::Value& val,
                                                          const std::string& targetTypeName);

        value::Value toPrimitive(const value::Value& val, const std::string& typeName);

        void throwIncompatibleCastError(const std::string& className, const std::string& targetTypeName);
        [[noreturn]] void throwCastError(const std::string& message);
    };
}
