#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <list>
#include <map>
#include <memory>
#include <vector>
#include <optional>
#include <utility>
#include <string>
#include <string_view>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <iosfwd>
#include "OpCode.hpp"
#include "ExceptionTable.hpp"
#include "LambdaInterfaceTable.hpp"
#include "LambdaSites.hpp"
#include "LibraryReference.hpp"
#include "SiteKey.hpp"
#include "../../errors/SourceLocation.hpp"
#include "../../value/ValueType.hpp"
#include "../../environment/registry/NativeDelegate.hpp"

namespace runtimeTypes::klass { class ClassDefinition; }
namespace runtimeTypes::global { class VariableDefinition; }
namespace value { enum class PrimitiveTypeTag : uint8_t; }
namespace vm::runtime::utils { class StaticFieldBindings; }
namespace vm::bytecode { class BytecodeReader; }

namespace vm::bytecode
{
    struct FunctionNameHandle
    {
        uint32_t id;
        constexpr bool operator==(FunctionNameHandle other) const { return id == other.id; }
        constexpr bool operator!=(FunctionNameHandle other) const { return id != other.id; }
    };

    inline constexpr FunctionNameHandle INVALID_FN_HANDLE{ UINT32_MAX };

    class BytecodeProgram
    {
    public:
        struct FunctionMetadata;

        static constexpr uint8_t INSTR_FLAG_NONNULL_RECEIVER = 0x01;
        // The receiver is the source of a for-each: a null is reported as that.
        static constexpr uint8_t INSTR_FLAG_LOOP_SOURCE = 0x02;

        struct CachedInstructionState
        {
            const FunctionMetadata*                     cachedFuncMetadata        = nullptr;
            size_t                                      cachedStartOffset         = 0;
            const BytecodeProgram*                      cachedProgram             = nullptr;
            size_t                                      cachedProgramIndex        = 0;
            ::environment::registry::NativeDelegate     cachedNativeFunc          = {};
            const runtimeTypes::klass::ClassDefinition* cachedMethodShape         = nullptr;
            const FunctionMetadata*                     cachedMethodFunc          = nullptr;
            const BytecodeProgram*                      cachedMethodProgram       = nullptr;
            size_t                                      cachedMethodProgramIndex  = 0;
            FunctionNameHandle                          cachedMethodQualifiedName { INVALID_FN_HANDLE };
            std::string                                 cachedMethodDefiningClassName;
            uint8_t                                     cachedDeoptCount          = 0;

            std::array<const runtimeTypes::klass::ClassDefinition*, 4> polyShapes{};
            std::array<const FunctionMetadata*,                     4> polyFuncs{};
            std::array<const BytecodeProgram*,                      4> polyPrograms{};
            std::array<size_t,                                      4> polyProgramIndices{};
            std::array<FunctionNameHandle,                          4> polyQualifiedNames{
                { INVALID_FN_HANDLE, INVALID_FN_HANDLE, INVALID_FN_HANDLE, INVALID_FN_HANDLE }
            };
            std::array<std::string,                                 4> polyDefiningClassNames;
            uint8_t                                                    polyEntryCount = 0;
            uint8_t                                                    polyCachedDeoptCount = 0;

            const runtimeTypes::klass::ClassDefinition* cachedFieldShape     = nullptr;
            size_t                                      cachedFieldIndex     = static_cast<size_t>(-1);
            uint8_t                                     cachedFieldDeoptCount = 0;

            runtimeTypes::global::VariableDefinition* cachedGlobalSlot = nullptr;

            uint32_t fusedSlot       = 0;
            uint8_t  fusedDeoptCount = 0;

            uint8_t  observedValueType = 0xFF;

            // BIND_TYPE_ARGS resolved-binding cache. Populated on first
            // execution when every binding kind is Concrete (the rawValue
            // string is the resolved type name itself, no per-call walk
            // needed). Subsequent calls bulk-copy these pairs into the
            // pending map and skip the per-binding constant-pool indexing
            // and Concrete/ForwardFromCaller branch. Empty by default;
            // ForwardFromCaller bindings are NOT cached (they depend on
            // the caller frame state, which changes per call).
            std::vector<std::pair<std::string, std::string>> cachedTypeArgBindings;
            bool cachedTypeArgBindingsValid = false;

            // jit_call_function_ic per-IP probe cache. The first call at this
            // IP probes jitCodeCache + nativeRegistry; subsequent calls reuse
            // the result. cachedJitFnPtr stores the JitFunction (or null when
            // the callee isn't JIT-compiled). cachedFrameName is pre-interned
            // for fast tryJitDispatchResolved use. jitProbeDone gates re-probe.
            //
            // Trade-off: a callee that gets JIT-compiled AFTER first probe at
            // this site won't be picked up. For hot loops (the only case that
            // matters for perf) the callee is either compiled before the loop
            // starts or never — re-polling per call would re-introduce the
            // hashmap probe cost the cache exists to eliminate.
            void* cachedJitFnPtr = nullptr;
            FunctionNameHandle cachedFrameName{ INVALID_FN_HANDLE };
            bool jitProbeDone = false;
        };

        // MYT-313: Inline-slot Instruction layout.
        //
        // Replaces the prior `std::vector<uint64_t> operands` (24-byte vector
        // header + per-instruction heap allocation for any non-empty operand
        // list) with three inline operand slots plus a heap overflow array
        // used only when the operand count exceeds 3.
        //
        // Operand storage rule (SPLIT layout):
        //   operands[0..min(2,count-1)] always live in inlineOperands[].
        //   operands[3..count-1] (when present) live in overflow[0..count-4].
        //
        // This means `inlineOperands[K]` for K in [0,2] is ALWAYS the correct
        // value regardless of total operand count — the hot-path callers
        // (LOAD_LOCAL, JUMP, PUSH_INT, ...) access operands [0..2] directly
        // with no branch. Variadic opcodes (LAMBDA, BIND_TYPE_ARGS,
        // NEW_OBJECT_WITH_FIELDS) use operandAt(K) for K >= 3, which dispatches
        // to overflow[K-3].
        //
        // Operand-count audit across the codebase: 99.2% of accesses target
        // operands[0..2] and become direct inline-array reads with zero
        // overhead vs. the old vector pointer-chase.
        struct Instruction
        {
            OpCode   opcode;                       // 1B
            uint8_t  flags = 0;                    // 1B
            uint8_t  operandCount = 0;             // 1B (total operands; 0..255)
            uint8_t  _reserved1 = 0;               // 1B padding
            uint32_t _reserved2 = 0;               // 4B padding (alignment)
            uint64_t inlineOperands[3] = {0, 0, 0};// 24B (operands[0..2])
            std::unique_ptr<uint64_t[]> overflow;  // 8B (operands[3..]; null iff count <= 3)
            // total: 40 bytes

            Instruction();
            Instruction(OpCode op);
            Instruction(OpCode op, uint64_t operand1);
            Instruction(OpCode op, uint64_t operand1, uint64_t operand2);
            Instruction(OpCode op, std::vector<uint64_t> ops);

            Instruction(const Instruction& other);
            Instruction(Instruction&& other) noexcept = default;
            Instruction& operator=(const Instruction& other);
            Instruction& operator=(Instruction&& other) noexcept = default;
            ~Instruction() = default;

            // === Read access ===
            bool hasOperands() const noexcept { return operandCount > 0; }
            size_t numOperands() const noexcept { return operandCount; }

            // Generic read; handles inline/overflow split.
            // For K in [0,2] callers should prefer `inlineOperands[K]` directly.
            uint64_t operandAt(size_t i) const noexcept {
                return i < 3 ? inlineOperands[i] : overflow[i - 3];
            }

            // === Mutation ===
            void clearOperands() noexcept {
                operandCount = 0;
                overflow.reset();
            }

            // Replace operands with a single value (fusion / IC promotion paths).
            void setSingleOperand(uint64_t v) noexcept {
                operandCount = 1;
                inlineOperands[0] = v;
                overflow.reset();
            }

            // Take another instruction's operands; opcode and flags stay.
            void copyOperandsFrom(const Instruction& other) {
                const OpCode ownOpcode = opcode;
                const uint8_t ownFlags = flags;
                *this = other;
                opcode = ownOpcode;
                flags = ownFlags;
            }

            // Mutate operand[0] in place. Used by jump patching (target rewrite)
            // and peephole jump-threading. Operand 0 is always inline.
            void setOperand0(uint64_t v) noexcept {
                inlineOperands[0] = v;
            }

            void setOperandAt(size_t i, uint64_t v) noexcept {
                if (i < 3) {
                    inlineOperands[i] = v;
                } else {
                    overflow[i - 3] = v;
                }
            }

            // Load `count` operands from a contiguous source buffer (deserialize
            // path). Allocates overflow only if count > 3.
            void loadOperands(const uint64_t* src, size_t count);
        };

        struct ConstantPool
        {
            std::vector<int64_t> integers;
            std::vector<double> floats;
            std::vector<std::string> strings;
            std::unordered_map<std::string, size_t> stringIndexMap;

            size_t addInteger(int64_t value);
            size_t addFloat(double value);
            size_t addString(const std::string& value);
            int64_t getInteger(size_t index) const;
            double getFloat(size_t index) const;
            const std::string& getString(size_t index) const;

            // The string as a script value. The pool drops a text with its last
            // copy, so a literal that a loop passes to a call would be pooled
            // anew in every round if the program did not hold it.
            const value::Value& getLiteral(size_t index) const
            {
                const bool known = index < literals.size() && literals[index].tag() == value::ValueType::STRING;
                return known ? literals[index] : makeLiteral(index);
            }

            // Drops the strings from `count` on.
            void shrinkStrings(size_t count);

        private:
            // Indexed like `strings`; filled by the first push of each one.
            mutable std::vector<value::Value> literals;
            const value::Value& makeLiteral(size_t index) const;
        };

        struct GlobalVariableMetadata
        {
            std::string name;
            std::string typeName;
            value::ValueType type;
            bool isFinal;
        };

        struct TypedAnnotationArg
        {
            std::string key;
            uint8_t valueType;
            int64_t intVal = 0;
            double  floatVal = 0.0;
            bool    boolVal = false;
            std::string stringVal;
            std::vector<std::string> arrayVal;
            std::vector<int64_t> intArrayVal;
            std::vector<double> floatArrayVal;
            std::vector<bool> boolArrayVal;
            std::vector<std::string> stringArrayVal;
        };

        struct AnnotationData
        {
            std::string name;
            std::vector<TypedAnnotationArg> typedArguments;
            errors::SourceLocation location;
        };

        struct FunctionMetadata
        {
            std::string name;
            std::string mangledName;
            size_t startOffset = 0;
            // INVARIANT (MYT-368): instructionCount always equals the number of
            // instructions actually belonging to this function in the program's
            // instruction stream — i.e. [startOffset, startOffset + instructionCount)
            // is exactly the function body, end-to-end in memory and on disk.
            // Maintained by BytecodeProgram::replaceInstructions /
            // removeInstructions, which call shrinkContainingFunction before
            // mutating the instruction vector.
            size_t instructionCount = 0;
            size_t localCount = 0;
            size_t parameterCount = 0;
            std::vector<std::string> parameterNames;
            std::vector<std::string> parameterTypes;
            std::vector<bool> parameterNullable;
            std::string returnType;
            bool isStatic = false;
            bool isNative = false;
            bool isAsync = false;
            std::vector<std::string> genericTypeParameters;
            // MYT-752 (.mtc v23): bound strings of each type parameter, parallel
            // to genericTypeParameters.
            std::vector<std::vector<std::string>> genericTypeParameterBounds;
            std::vector<std::string> localVariableNames;
            ExceptionTable exceptionTable;
            std::vector<AnnotationData> annotations;
            std::vector<std::vector<AnnotationData>> parameterAnnotations;
            std::vector<std::unordered_set<std::string>> parameterTypeParameterUsage;

            // Set at registration time when every parameterType is a primitive
            // (int, float, bool, string). Allows skipping the per-call
            // convertLambdaArgumentsToInterfaces probe on the hot path.
            bool allPrimitiveParams = false;

            bool hasNestedTypeParameters() const
            {
                for (const auto& usedParams : parameterTypeParameterUsage)
                {
                    if (!usedParams.empty())
                    {
                        return true;
                    }
                }
                return false;
            }
        };

        struct SourceLocation
        {
            uint32_t line;
            uint32_t column;
            std::string filename;
        };

        struct AnnotationParamSchemaData
        {
            std::string name;
            uint8_t declaredType;
            bool nullable;
            bool isArray;
            bool hasDefault;
            uint8_t defaultValueType = 0;
            int64_t defaultInt = 0;
            double  defaultFloat = 0.0;
            bool    defaultBool = false;
            std::string defaultString;
            std::vector<std::string> defaultStringArray;
            std::vector<int64_t> defaultIntArray;
            std::vector<double> defaultFloatArray;
            std::vector<bool> defaultBoolArray;
            std::vector<std::string> defaultTextArray;
        };

        struct AnnotationDeclData
        {
            std::string name;
            std::vector<AnnotationParamSchemaData> params;
            std::vector<AnnotationData> metaAnnotations;
        };

        struct FieldMetadata
        {
            std::string name;
            std::string type;
            bool isStatic;
            bool isFinal;
            bool isPrivate;
            bool isProtected;
            std::vector<AnnotationData> annotations;
            // MYT-611 (.mtc v16): the declared `?`, as
            // runtimeTypes::klass::FieldNullability's value (0 = unknown).
            uint8_t nullability = 0;
        };

        struct MethodMetadata
        {
            std::string name;
            std::string returnType;
            std::vector<std::string> parameterTypes;
            std::vector<std::string> parameterNames;
            bool isStatic;
            bool isFinal;
            bool isPrivate;
            bool isProtected;
            bool isAbstract;
            size_t startOffset;
            std::vector<AnnotationData> annotations;
            std::vector<std::vector<AnnotationData>> parameterAnnotations;
            bool returnNullable = false;  // MYT-611 (.mtc v16): declared `?`
            // MYT-596 / MYT-615 (.mtc v17): each parameter's declared `?`,
            // parallel to parameterTypes (which record the type without it).
            std::vector<bool> parameterNullable;
            // MYT-631 (.mtc v18): an instance method of a value class that
            // assigns a field of `this`.
            bool mutatesThis = false;
            // MYT-545 (.mtc v19): the reflective facts of source. The type
            // parameters the method declares (`<U extends Base>`), each with
            // its bound strings (parallel to typeParameters), and the key the
            // compiled function is registered under (MemberLinkName).
            bool isAsync = false;
            bool isSynthetic = false;
            std::vector<std::string> typeParameters;
            std::vector<std::vector<std::string>> typeParameterBounds;
            std::string linkName;
        };

        struct ConstructorMetadata
        {
            std::vector<std::string> parameterTypes;
            std::vector<std::string> parameterNames;
            size_t startOffset;
            std::vector<AnnotationData> annotations;
            std::vector<std::vector<AnnotationData>> parameterAnnotations;
            // MYT-611 (.mtc v16). `access` is ast::AccessModifier's value.
            // A trivial constructor only copies parameters into fields
            // (TrivialConstructorMarker); the copies are stored by field
            // name, because field indices are rebuilt when the class is
            // loaded.
            uint8_t access = 1;
            bool trivial = false;
            std::vector<std::pair<std::string, size_t>> trivialAssignments;
            // MYT-545 (.mtc v19): the key the compiled constructor is
            // registered under (MemberLinkName).
            std::string linkName;
        };

        struct ClassMetadata
        {
            std::string name;
            std::string parentClassName;
            std::vector<std::string> implementedInterfaces;
            std::vector<std::string> genericParameters;
            bool isAbstract;
            bool isFinal;
            bool isValueClass;
            std::vector<AnnotationData> annotations;
            std::vector<FieldMetadata> instanceFields;
            std::vector<FieldMetadata> staticFields;
            std::vector<MethodMetadata> instanceMethods;
            std::vector<MethodMetadata> staticMethods;
            std::vector<ConstructorMetadata> constructors;
            // MYT-545 (.mtc v19): the top-level visibility
            // (ast::VisibilityModifier's value: 0 public, 1 private) and the
            // bound strings of each generic parameter (parallel to
            // genericParameters).
            uint8_t visibility = 0;
            std::vector<std::vector<std::string>> genericParameterBounds;
            // MYT-737 (.mtc v22): ClassNode::getCodeFingerprint.
            uint64_t codeFingerprint = 0;
        };

        struct InterfaceMethodSignature
        {
            std::string name;
            std::string returnType;
            std::vector<std::string> parameterTypes;
            std::vector<std::string> parameterNames;
            std::vector<std::string> genericTypeParameters;
            bool returnNullable = false;  // MYT-611 (.mtc v16): declared `?`
            // MYT-615 (.mtc v17): each parameter's declared `?`, parallel to
            // parameterTypes.
            std::vector<bool> parameterNullable;
            // MYT-545 (.mtc v19): bound strings of each method type parameter,
            // parallel to genericTypeParameters.
            std::vector<std::vector<std::string>> genericTypeParameterBounds;
            // MYT-651 (.mtc v20): `function async m()`, the method's retained
            // annotations, and each parameter's (parallel to parameterNames).
            bool isAsync = false;
            std::vector<AnnotationData> annotations;
            std::vector<std::vector<AnnotationData>> parameterAnnotations;
        };

        struct InterfaceMetadata
        {
            std::string name;
            std::vector<std::string> genericParameters;
            std::vector<InterfaceMethodSignature> methods;
            std::vector<std::string> extendsInterfaces;
            bool isFinal = false;
            // MYT-545 (.mtc v19): the interface's annotations and the bound
            // strings of each generic parameter (parallel to genericParameters).
            std::vector<AnnotationData> annotations;
            std::vector<std::vector<std::string>> genericParameterBounds;
            // MYT-757 (.mtc v23): the file that declares it, which no code of
            // its own tells, as a class's does.
            std::string sourceFile;
        };

    private:
        std::vector<Instruction> instructions;
        ConstantPool constantPool;
        std::unordered_map<std::string, FunctionMetadata> functions;
        // MYT-629: next N of nextLambdaName(); not serialized.
        size_t nextLambdaIndex = 0;
        std::vector<std::string> functionIndexToName;
        std::unordered_map<std::string, size_t> functionNameToIndex;
        // The same indices by the name up to its signature ("f/int" -> "f").
        std::unordered_map<std::string, std::vector<size_t>> functionIndicesByCallName;

        // A lookup table derived from this program's own containers: it holds
        // pointers or views into them. A copy of the program (clone()) must
        // not carry it over, or the copy points into the original and reads
        // freed memory once the original is gone (MYT-641). A copy starts
        // with the table empty and fills it on first use; a move keeps it,
        // because the containers' elements keep their addresses.
        //
        // The inline caches (cachedStates) cannot be handled that way: once a
        // VM runs the program, its instructions are rewritten in place to
        // cached and specialized forms, and their state points at this
        // program's functions and at that VM's classes and JIT code. Some
        // rewrites (ADD to ADD_INT) are recorded only in the VM, so a copy
        // cannot be turned back into the generic program either. Hence
        // MYT-645: a program is not copyable, and clone() refuses a program
        // a VM has taken (vmClaim). For a second run, compile the source
        // again.
        template <typename Table>
        struct OwnTable : Table
        {
            OwnTable() = default;
            OwnTable(const OwnTable&) : Table() {}
            OwnTable& operator=(const OwnTable& other)
            {
                if (this != &other)
                {
                    static_cast<Table&>(*this) = Table();
                }
                return *this;
            }
            OwnTable(OwnTable&&) noexcept = default;
            OwnTable& operator=(OwnTable&&) noexcept = default;
        };

        mutable std::deque<std::string> frameNameById;
        // Keyed by views into frameNameById; values index it.
        mutable OwnTable<std::unordered_map<std::string_view, uint32_t>> frameNameToId;
        // Pointers into `functions`, indexed like frameNameById.
        mutable OwnTable<std::vector<const FunctionMetadata*>> frameNameToMeta;
        // Fills the two tables above from frameNameById and `functions`
        // (after a copy left them empty).
        void rebuildFrameTables() const;
        bool frameTablesStale() const { return frameNameToMeta.size() != frameNameById.size(); }
        // Indexed by instruction offset; empty where an instruction has no
        // recorded location.
        //
        // MYT-626: this was an unordered_map keyed by offset. Every peephole
        // rewrite that changes the program's length shifts the locations of
        // all later instructions, which re-keyed half the map (collect, sort,
        // extract and re-insert each node): about half of the bytecode
        // optimizer's time on a standard-library import. Here a shift is one
        // vector erase or insert. Serialized entries are written in offset
        // order (they used to follow the map's hash order).
        std::vector<std::optional<SourceLocation>> sourceLocations;
        std::vector<ClassMetadata> classes;
        std::vector<InterfaceMetadata> interfaces;
        std::vector<AnnotationDeclData> annotationDeclarations;
        std::vector<std::string> staticInitializerFunctions;
        LambdaInterfaceTable lambdaInterfaceTable;
        std::vector<GlobalVariableMetadata> globalVariables;
        ExceptionTable globalExceptionTable;
        size_t entryPoint;
        size_t topLevelLocalCount = 0;
        std::vector<std::string> topLevelLocalNames;
        std::string sourceFilePath;
        std::vector<LibraryReference> libraries;

        // One byte per instruction offset (plus one past the end), nonzero
        // where a fused superinstruction must not start or continue.
        //
        // MYT-626: this was an unordered_set cleared on every emit() and
        // rebuilt, node by node, after every peephole rewrite: a third of
        // the bytecode optimizer's time on a standard-library import.
        mutable std::vector<uint8_t> fusionUnsafeTargets;
        mutable bool fusionUnsafeTargetsBuilt = false;
        void buildFusionUnsafeTargets() const;
        void markFusionUnsafe(size_t offset) const
        {
            if (offset < fusionUnsafeTargets.size()) fusionUnsafeTargets[offset] = 1;
        }
        void invalidateFusionUnsafeTargets() const { fusionUnsafeTargetsBuilt = false; }

        mutable std::set<size_t> suspensionSites;

        mutable std::unordered_map<size_t, CachedInstructionState> cachedStates;

        // MYT-645: set once a VM takes the program (setProgram,
        // addLoadedProgram, execute, runStaticInitializers). From then on the
        // VM rewrites its instructions and fills its side tables, so clone()
        // refuses it. A copy starts untaken; a move carries the claim along.
        struct VmClaim
        {
            bool taken = false;
            VmClaim() = default;
            VmClaim(const VmClaim&) noexcept {}
            VmClaim& operator=(const VmClaim&) noexcept { taken = false; return *this; }
            VmClaim(VmClaim&&) noexcept = default;
            VmClaim& operator=(VmClaim&&) noexcept = default;
        };
        mutable VmClaim vmClaim;

        // MYT-719: this program's id, unique in the process and never reused,
        // so what a VM keeps for a program cannot be found by another one at
        // the same address or in the same program slot. A copy gets its own;
        // a move carries it along and leaves the source with a new one.
        struct Identity
        {
            uint32_t id = next();
            Identity() = default;
            Identity(const Identity&) noexcept {}
            Identity& operator=(const Identity&) noexcept { id = next(); return *this; }
            Identity(Identity&& other) noexcept : id(other.id) { other.id = next(); }
            Identity& operator=(Identity&& other) noexcept
            {
                if (this != &other)
                {
                    id = other.id;
                    other.id = next();
                }
                return *this;
            }
            static uint32_t next() noexcept;  // starts at 1
        };
        Identity identity;

    public:
        // MYT-TBD (box/unbox perf): per-classIndex cache for the primitive-
        // wrapper allocation fast path used by jit_new_value_object. First
        // call resolves (className -> ClassDefinition, PrimitiveTypeTag,
        // valueFieldAtIndex0); subsequent calls skip the per-call string
        // dispatch + ClassRegistry hashmap + getFieldIndex hashmap. Indexed
        // by the constant-pool string index for the class name (same value
        // NEW_VALUE_OBJECT passes through inlineOperands[0]).
        //
        // `tag == PrimitiveTypeTag::NONE` after resolution means the class
        // is NOT a primitive wrapper (Int/Float/Bool/String with
        // "value" at field 0); the helper falls through to createObjectFromJit.
        struct PrimitiveWrapperResolution
        {
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef;
            value::PrimitiveTypeTag tag{};
            bool resolved = false;
        };
        mutable std::vector<PrimitiveWrapperResolution> primitiveWrapperCache;

        // MYT-738: what this program's static field names are bound to; null
        // until the first access (StaticFieldBindings::at).
        mutable std::shared_ptr<runtime::utils::StaticFieldBindings> staticFieldBindings;

        // MYT-TBD (box/unbox perf): per-(className constant index, argCount)
        // cache for JIT NEW_OBJECT allocation sites. A hot generic allocation
        // like `new Box<Int>(...)` previously reparsed the generic class name,
        // looked up the class, selected the same constructor, and copied the
        // same trivial-constructor assignment table every iteration. The JIT
        // helper now resolves that once and reuses it when the constructor
        // choice is unambiguous for the arity.
        //
        // `resolved` without a `classDef` means "known unsafe for the direct
        // path"; callers must fall back to VirtualMachine::createObjectFromJit to
        // preserve overload/access/error behavior.
        struct ObjectConstructionResolution
        {
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef;
            std::unordered_map<std::string, std::string> genericTypeBindings;
            std::vector<std::pair<size_t, size_t>> trivialFieldIndexAssignments;
            size_t argCount = 0;
            bool resolved = false;
        };
        mutable std::unordered_map<uint64_t, ObjectConstructionResolution> objectConstructionCache;

    private:

        // MYT-313: program-owned stable copies of operand slices for JIT helpers
        // that need to embed a raw operand-array pointer as an immediate
        // (STRUCT_HASH_INT / STRUCT_EQ_INT). Inline operands live inside the
        // Instruction object and would move if the std::vector<Instruction>
        // reallocates; this side-table holds heap-stable copies whose address
        // is valid for the program's lifetime.
        //
        // Using std::list (not std::vector) so element addresses remain stable
        // as new slices are appended — vector would invalidate previously
        // returned pointers on reallocation.
        mutable std::list<std::vector<uint64_t>> jitStableSlotPool;

    public:
        BytecodeProgram();
        BytecodeProgram(BytecodeProgram&&) = default;
        BytecodeProgram& operator=(BytecodeProgram&&) = default;
        // MYT-645: no implicit copy (see OwnTable above): a copy of a program
        // a VM has run would carry inline caches that point into the
        // original. Move it, or clone() one that has not run.
        BytecodeProgram& operator=(const BytecodeProgram&) = delete;
        ~BytecodeProgram() = default;

        // A copy of a program no VM has taken (as the compiler or the .mtc
        // reader produced it). Throws std::logic_error for a program a VM has
        // taken: compile the source again instead.
        BytecodeProgram clone() const;
        // Called by the VM when it takes the program (see vmClaim).
        void markTakenByVm() const noexcept { vmClaim.taken = true; }
        bool isTakenByVm() const noexcept { return vmClaim.taken; }

        // MYT-719: the keys of a VM's per-function and per-instruction tables.
        uint32_t id() const noexcept { return identity.id; }
        SiteKey siteKey(size_t offset) const noexcept { return SiteKey(identity.id, offset); }

    private:
        // Only clone() copies.
        BytecodeProgram(const BytecodeProgram&) = default;

    public:
        // Materialize a stable, heap-owned copy of operand slice
        // [start, start+count) drawn from `instr` and return a pointer that
        // remains valid for the program's lifetime. JIT-compile call sites
        // embed this pointer as an immediate.
        const uint64_t* materializeStableOperandSlice(
            const Instruction& instr, size_t start, size_t count) const;

        // MYT-318: One-shot bytecode validator. Verifies that every
        // instruction in the stream carries at least the minimum number of
        // operands its opcode requires (OpCodeOperands). Runs on what the
        // compiler made, so executors on the hot path can drop their
        // defensive `if (numOperands() == 0) throw...` checks; a program read
        // from a file passes the whole BytecodeVerifier. Throws
        // std::runtime_error on violation; otherwise returns.
        void validateInstructionOperands() const;

        void emit(OpCode opcode);
        void emit(OpCode opcode, uint64_t operand);
        void emit(OpCode opcode, uint64_t operand1, uint64_t operand2);
        void emit(OpCode opcode, const std::vector<uint64_t>& operands);

        size_t getCurrentOffset() const;
        void patchJump(size_t instructionIndex, uint64_t targetOffset);
        void setLastInstructionFlags(uint8_t flags);

        const Instruction& getInstruction(size_t offset) const;
        Instruction& getMutableInstruction(size_t offset);
        const std::vector<Instruction>& getInstructions() const;
        size_t getInstructionCount() const;

        CachedInstructionState& getOrCreateCachedState(size_t ip) const
        {
            return cachedStates[ip];
        }
        const CachedInstructionState* findCachedState(size_t ip) const
        {
            auto it = cachedStates.find(ip);
            return it == cachedStates.end() ? nullptr : &it->second;
        }

        // Plugin unload hook: zero every populated cachedNativeFunc slot.
        // After a plugin is unloaded, any IC entry holding a NativeDelegate
        // whose `invoke` pointer lives in the unloaded image would jump into
        // freed code on next dispatch. This resets all FFI-cached slots and
        // forces the next call at each IP to re-resolve via NativeRegistry,
        // which will now miss for the unregistered names. Other cache fields
        // (cachedFuncMetadata, method-IC entries, etc.) are preserved.
        void clearNativeCacheSlots() const
        {
            for (auto& [ip, state] : cachedStates)
            {
                state.cachedNativeFunc = ::environment::registry::NativeDelegate{};
            }
        }

        // MYT-322: invalidation hook for jit_call_function_ic's IC slot.
        // After JitCodeCache::invalidate releases native code, any slot
        // holding the freed pointer in cachedJitFnPtr must be zeroed before
        // the next warm dispatch. Mirrors
        // InlineCacheTable::clearCachedJitForFunction on the method-IC side
        // (function-IC slots live here on BytecodeProgram, not in the
        // global ICTable, so they need a separate scrub). cachedFuncMetadata
        // / cachedFrameName / cachedProgram stay populated: they describe
        // the bytecode-level identity, which the native-code eviction
        // doesn't affect. The next call at that IP re-probes the JIT
        // pointer only.
        void clearCachedJitFnPtrFor(const void* evictedJit) const
        {
            if (!evictedJit) return;
            for (auto& [ip, state] : cachedStates)
            {
                if (state.cachedJitFnPtr == evictedJit) state.cachedJitFnPtr = nullptr;
            }
        }

        // MYT-719: forgets every class, function and compiled code a site has
        // cached; each site resolves again on its next run. For when a loaded
        // program goes away: any of them may be that program's. What describes
        // this program alone (fused operands, deopt counts, natives) stays.
        void clearCachedTargets() const;

        bool isFusionUnsafeTarget(size_t offset) const;

        // Offsets where a run had to wait for a pending promise: the AWAIT,
        // and the calls that led to it. Compiled code cannot be suspended, so
        // the JIT leaves a function or loop with such an offset alone.
        void noteSuspension(size_t offset) const { suspensionSites.insert(offset); }
        bool suspendsWithin(size_t first, size_t last) const
        {
            const auto it = suspensionSites.lower_bound(first);
            return it != suspensionSites.end() && *it <= last;
        }

        void replaceInstructions(size_t offset, size_t count, const std::vector<Instruction>& newInstructions);
        void removeInstructions(size_t offset, size_t count);
        std::vector<Instruction> getInstructionRange(size_t start, size_t end) const;
        void updateAllJumpOffsets();
        void updateFunctionOffsets(size_t removalOffset, int delta);
        void updateExceptionTableOffsets(size_t removalOffset, int delta);

        ConstantPool& getConstantPool();
        const ConstantPool& getConstantPool() const;

        void setTopLevelLocalCount(size_t count) { topLevelLocalCount = count; }
        size_t getTopLevelLocalCount() const { return topLevelLocalCount; }
        void setTopLevelLocalNames(const std::vector<std::string>& names) { topLevelLocalNames = names; }
        void setTopLevelLocalName(size_t slot, const std::string& name)
        {
            if (slot >= topLevelLocalNames.size())
            {
                topLevelLocalNames.resize(slot + 1);
            }
            topLevelLocalNames[slot] = name;
            if (slot + 1 > topLevelLocalCount)
            {
                topLevelLocalCount = slot + 1;
            }
        }
        const std::vector<std::string>& getTopLevelLocalNames() const { return topLevelLocalNames; }

        void registerFunction(const std::string& name, const FunctionMetadata& metadata);
        // A top-level function, under its bare name and `metadata.mangledName`
        // ("f/int"). MYT-721: an overload without parameters has no signature,
        // so the bare name is its only one and no other overload takes it.
        void registerTopLevelFunction(const std::string& name, const FunctionMetadata& metadata);

        // MYT-629: the name of the next lambda compiled into this program,
        // `__lambda_<N>` with N counted per program (skipping names already
        // registered). The count was process-wide: the same source compiled
        // to other names, and another .mtc, after other compiles.
        std::string nextLambdaName();

        // MYT-626 (BytecodeProgram_FunctionRanges.cpp): whether two offsets
        // lie in the same innermost function, or both in global code.
        bool inSameFunction(size_t offset1, size_t offset2) const;
        // Forgets which functions exist and in what order; the next
        // inSameFunction() collects them again. For a pass to call before it
        // starts, in case function metadata was changed from outside this
        // class's own edit operations.
        void invalidateFunctionRanges() const;
        // The innermost function whose code holds `offset`; null for the script's.
        const FunctionMetadata* functionAround(size_t offset) const;
        // The code, start and end, of the functions in [start, end) other than
        // one that is all of it, by their start.
        std::vector<std::pair<size_t, size_t>> functionsWithin(size_t start, size_t end) const;
        // MYT-754: the lambdas that a function, or the script, with the code
        // [start, end) creates. Found once: the JIT asks at every compile, and
        // for every loop.
        const CodeLambdas& lambdasOf(size_t start, size_t end) const;
        const FunctionMetadata* getFunction(const std::string& name) const;
        // The function a call by `name` means when the program has none of that
        // very name: "f/Box<A?>" for "f/Box<A>", as a library may have changed
        // the `?` since the call was compiled. Frames of either name are its.
        const FunctionMetadata* findFunctionIgnoringNullability(const std::string& name) const;
        const std::unordered_map<std::string, FunctionMetadata>& getFunctions() const;
        // The functions a call by `callName` can mean, in the order they were
        // registered: those named "callName" or "callName/<signature>".
        std::vector<const FunctionMetadata*> findFunctionsCalled(const std::string& callName) const;
        size_t getFunctionIndex(const std::string& name) const;
        const FunctionMetadata* getFunctionByIndex(size_t index) const;
        size_t getFunctionCount() const;

        FunctionNameHandle internFrameName(std::string_view name) const;
        const std::string& getFrameName(FunctionNameHandle handle) const;
        const FunctionMetadata* getFunctionMeta(FunctionNameHandle handle) const;

        void registerGlobalVariable(const GlobalVariableMetadata& metadata);
        const std::vector<GlobalVariableMetadata>& getGlobalVariables() const;

        ExceptionTable& getGlobalExceptionTable();
        const ExceptionTable& getGlobalExceptionTable() const;
        // The handlers of the function `name`, those of top-level code for an
        // empty name. Null when there is no such function.
        ExceptionTable* exceptionTableOf(const std::string& name);

        // How much the program holds at one point of its compilation
        // (BytecodeProgram_Checkpoint.cpp).
        struct Checkpoint
        {
            size_t instructions;
            size_t integers;
            size_t floats;
            size_t strings;
            size_t functions;
            size_t frameNames;
            size_t nextLambdaIndex;
            size_t lambdaInterfaces;
            size_t globalVariables;
            size_t topLevelLocalCount;
            std::vector<std::string> topLevelLocalNames;
            std::string body;         // the function being compiled, empty for top-level code
            ExceptionTable handlers;  // of `body`
        };
        Checkpoint checkpoint(const std::string& body) const;
        // Takes back what was compiled since then, for code that is checked
        // and never runs. Nothing that stays may refer to it.
        void takeBack(Checkpoint since);

        void addSourceLocation(size_t instructionOffset, uint32_t line, uint32_t column, const std::string& filename);
        const SourceLocation* getSourceLocation(size_t instructionOffset) const;

        void setEntryPoint(size_t offset);
        size_t getEntryPoint() const;

        void setSourceFilePath(const std::string& path);
        const std::string& getSourceFilePath() const;

        // The libraries it was compiled with, dependencies first (MYT-757).
        void setLibraries(std::vector<LibraryReference> references) { libraries = std::move(references); }
        const std::vector<LibraryReference>& getLibraries() const { return libraries; }

        void registerClass(const ClassMetadata& classMeta);
        const std::vector<ClassMetadata>& getClasses() const;
        // MYT-611: records that constructor `constructorIndex` of `className`
        // only copies parameters into fields (set once the class's bodies are
        // compiled, so a loaded program keeps the constructor fast path).
        void markTrivialConstructor(const std::string& className, size_t constructorIndex,
                                    std::vector<std::pair<std::string, size_t>> copies);

        void addInterface(const InterfaceMetadata& interfaceMeta);
        const std::vector<InterfaceMetadata>& getInterfaces() const;

        void addAnnotationDeclaration(const AnnotationDeclData& declData);
        const std::vector<AnnotationDeclData>& getAnnotationDeclarations() const;

        void addStaticInitializerFunction(const std::string& functionName);
        const std::vector<std::string>& getStaticInitializerFunctions() const;

        LambdaInterfaceTable& lambdaInterfaces() { return lambdaInterfaceTable; }
        const LambdaInterfaceTable& lambdaInterfaces() const { return lambdaInterfaceTable; }

        bool hasAsyncFunctions() const;
        bool hasAwaitInstructions() const;

        std::string disassemble() const;
        void serialize(std::ostream& out) const;
        static BytecodeProgram deserialize(std::istream& in);

    private:
        void writeBody(std::ostream& out) const;
        void readBody(BytecodeReader& in);
        void writeConstantPool(std::ostream& out) const;
        void readConstantPool(BytecodeReader& in);
        void writeInstructions(std::ostream& out) const;
        void readInstructions(BytecodeReader& in);
        void writeFunctions(std::ostream& out) const;
        void readFunctions(BytecodeReader& in);
        void writeSourceLocations(std::ostream& out) const;
        void readSourceLocations(BytecodeReader& in);
        void writeClasses(std::ostream& out) const;
        void readClasses(BytecodeReader& in);
        void writeInterfaces(std::ostream& out) const;
        void readInterfaces(BytecodeReader& in);
        void writeGlobalExceptionTable(std::ostream& out) const;
        static void readExceptionTable(BytecodeReader& in, ExceptionTable& table);
        void writeAnnotationDeclarations(std::ostream& out) const;
        void readAnnotationDeclarations(BytecodeReader& in);
        static void writeAnnotationList(std::ostream& out, const std::vector<AnnotationData>& list);

        void takeBackConstants(const Checkpoint& since);
        void takeBackFunctions(const Checkpoint& since);

        void updateSourceLocationsAfterOffset(size_t afterOffset, int delta);
        // Drops the recorded locations of [offset, offset + count).
        void clearSourceLocations(size_t offset, size_t count);

        // MYT-626: see BytecodeProgram_FunctionRanges.cpp.
        mutable std::vector<const FunctionMetadata*> functionsByStart;
        mutable std::vector<std::pair<size_t, size_t>> functionRanges;
        mutable std::vector<size_t> functionRangeReach;
        mutable const BytecodeProgram* functionRangeOwner = nullptr;
        mutable bool functionRangesStale = true;
        // lambdasOf(), by the code; forgotten with the ranges.
        mutable std::map<std::pair<size_t, size_t>, CodeLambdas> lambdasByCode;
        void refreshFunctionRanges() const;
        void requireFunctionRanges() const;
        long long containingFunctionRange(size_t offset) const;

        // MYT-368: maintain the FunctionMetadata.instructionCount invariant
        // when peephole / future passes mutate a function body in place.
        // `offset` is the start of the mutation; `oldCount` is the number of
        // instructions being removed at offset; `newCount` is the number
        // being inserted (0 for a pure removal). Called from
        // replaceInstructions and removeInstructions BEFORE the underlying
        // instruction-vector mutation. Throws std::runtime_error if the
        // mutation range straddles a function boundary.
        void shrinkContainingFunction(size_t offset, size_t oldCount, size_t newCount);

        void writeFieldMetadata(std::ostream& out, const FieldMetadata& field) const;
        void writeMethodMetadata(std::ostream& out, const MethodMetadata& method) const;
        void writeConstructorMetadata(std::ostream& out, const ConstructorMetadata& ctor) const;
        void writeClassMetadata(std::ostream& out, const ClassMetadata& classMeta) const;

        void writeInterfaceMethodSignature(std::ostream& out, const InterfaceMethodSignature& sig) const;
        void writeInterfaceMetadata(std::ostream& out, const InterfaceMetadata& meta) const;
    };
}

namespace std
{
    template <>
    struct hash<vm::bytecode::FunctionNameHandle>
    {
        size_t operator()(vm::bytecode::FunctionNameHandle h) const noexcept
        {
            return hash<uint32_t>{}(h.id);
        }
    };
}
