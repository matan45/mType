#pragma once
#include <cstdint>
#include <cstddef>
#include <array>
#include <memory>
#include <string>

// Forward declarations
namespace runtimeTypes::klass { class ClassDefinition; }
namespace vm::bytecode { class BytecodeProgram; }

namespace vm::jit::ic
{
    constexpr size_t IC_MAX_POLYMORPHIC_ENTRIES = 8;

    enum class ICState : uint8_t
    {
        UNINITIALIZED,
        MONOMORPHIC,
        POLYMORPHIC,
        MEGAMORPHIC
    };

    // ---- Field IC ----

    struct FieldICEntry
    {
        const runtimeTypes::klass::ClassDefinition* shape = nullptr;
        size_t fieldIndex = SIZE_MAX;
        // MYT-632: a store site's entry for a final field. Its hit path checks
        // the slot is still unassigned (utils::finalField), and the site is
        // never promoted to SET_FIELD_CACHED nor inlined by the JIT.
        bool isFinal = false;
    };

    struct FieldInlineCache
    {
        ICState state = ICState::UNINITIALIZED;
        uint8_t entryCount = 0;
        std::array<FieldICEntry, IC_MAX_POLYMORPHIC_ENTRIES> entries{};

        const FieldICEntry* lookup(const runtimeTypes::klass::ClassDefinition* shape) const
        {
            for (uint8_t i = 0; i < entryCount; ++i)
            {
                if (entries[i].shape == shape)
                {
                    return &entries[i];
                }
            }
            return nullptr;
        }

        bool addEntry(const runtimeTypes::klass::ClassDefinition* shape, size_t fieldIndex,
                      bool isFinal = false)
        {
            // Check for duplicate — shape already cached
            if (lookup(shape) != nullptr)
            {
                return true;  // Already present, no-op
            }

            if (entryCount >= IC_MAX_POLYMORPHIC_ENTRIES)
            {
                state = ICState::MEGAMORPHIC;
                return false;
            }

            entries[entryCount] = {shape, fieldIndex, isFinal};
            ++entryCount;

            if (entryCount == 1)
            {
                state = ICState::MONOMORPHIC;
            }
            else
            {
                state = ICState::POLYMORPHIC;
            }
            return true;
        }
    };

    // ---- Method IC ----

    // MYT-184 / MYT-315 / MYT-321: a per-entry cached JIT entry was first
    // tried in MYT-161 (tryDirectJitMethodDispatch), reverted in MYT-184
    // on the wrong diagnosis (the revert blamed cc.new_stack undersizing
    // for nested calls; the actual /GS-cookie corruption observed on
    // errorLargeExceptionData_pass.mt was MYT-321's unary-INT-on-boxed-slot
    // bug — orthogonal to nested asmjit frames). MYT-315 reintroduced the
    // slot for the emit-side direct call path; MYT-321 fixed the actual
    // root cause and turned direct dispatch on by default for both emit-
    // side and runtime-side (jit_call_method_ic warm path). The pointer is
    // stored as `const void*` to keep this header free of
    // <JitCodeCache.hpp>; the emitter and populators cast to
    // `vm::jit::JitFunction` (see JitCodeCache.hpp:17).

    enum class MethodProtocolFastKind : uint8_t
    {
        NONE,
        PRIMITIVE_HASH_CODE,
        PRIMITIVE_EQUALS
    };

    struct MethodICEntry
    {
        const runtimeTypes::klass::ClassDefinition* shape = nullptr;
        const void* funcMetadata = nullptr;
        size_t startOffset = 0;
        // Pre-resolved qualified function name (pointer into constant pool or cached string)
        std::string qualifiedName;
        // MYT-195: pre-resolved class prefix of qualifiedName (the "Foo" in
        // "Foo::bar"). Computed once at IC populate time so the hot dispatch
        // path avoids a per-call find("::") + substr() on every method call.
        // Empty when qualifiedName lacks "::" — matches the default-constructed
        // CallFrame::definingClassName the old per-call path left behind.
        std::string definingClassName;
        // MYT-163: receiver kind recorded at IC populate time. F-a inlining is
        // restricted to ObjectInstance receivers; ValueObject sites fall through
        // to the generic jit_call_method_ic path. The flag is still set for
        // ObjectInstance entries (as `false`) so eligibility can reject a site
        // without chasing the ClassDefinition vtable at emit time.
        bool receiverIsValueObject = false;
        // MYT-182: program that owns funcMetadata / startOffset. Library
        // callees live in loadedPrograms[programIndex]; without this, the
        // IC fast paths jump into the caller's bytecode and crash. Pointer
        // is kept for immediate use on the hot path; the index is pushed
        // onto CallFrame for restoration via ControlFlowExecutor return
        // handling.
        const bytecode::BytecodeProgram* program = nullptr;
        size_t programIndex = 0;
        // Protocol-level fast leaf for hot generic calls like K.hashCode()
        // and K.equals(K). Populated only when the resolved target is known
        // to be semantically equivalent to a direct field-0 primitive op.
        MethodProtocolFastKind protocolFastKind = MethodProtocolFastKind::NONE;
        // MYT-315: cached `vm::jit::JitFunction` (void(*)(JitContext*)) for
        // direct JIT-to-JIT dispatch after the inline shape guard passes.
        // Stored as void* to keep this header decoupled from JitCodeCache.hpp.
        // Null until populated; any path that invalidates the underlying
        // JIT code MUST zero this slot (see BytecodeProgram::clearMethodICCachedJit
        // and InlineCacheExecutor::deoptAndReprocess / deoptPolyAndReprocess).
        const void* cachedJit = nullptr;
        // jitFrameNameId of funcMetadata, filled in with the first direct call.
        mutable uint32_t frameNameId = UINT32_MAX;
        // The target is an `equals(Point other)` chosen for a call through
        // Object or a type parameter (utils::EqualsOverload): only an argument
        // of exactly `argumentClass` may take a fast path. Null sends every
        // argument to the generic call.
        bool checksArgument = false;
        const runtimeTypes::klass::ClassDefinition* argumentClass = nullptr;
    };

    // Phase 2c wider mega-IC tier. Once the inline POLY cache overflows we
    // promote new entries here instead of declaring MEGAMORPHIC dead. A small
    // open-addressed table absorbs 5-16 shapes; mega-tier hits still pay only
    // ~1-2 probe comparisons before dispatch, vs. a full runtime method
    // resolution. The POLY array remains the hot first-hit cache.
    struct WideMethodICTable
    {
        static constexpr size_t WIDE_CAPACITY = 16;
        static_assert((WIDE_CAPACITY & (WIDE_CAPACITY - 1)) == 0,
                      "WIDE_CAPACITY must be a power of two for the mask probe");

        std::array<MethodICEntry, WIDE_CAPACITY> entries{};
        uint8_t count = 0;

        static size_t hashShape(const runtimeTypes::klass::ClassDefinition* shape) noexcept
        {
            // ClassDefinition* alignment guarantees the low bits are zero;
            // shift them off so the index entropy comes from the meaningful
            // pointer bits.
            return (reinterpret_cast<uintptr_t>(shape) >> 4)
                   & static_cast<uintptr_t>(WIDE_CAPACITY - 1);
        }

        const MethodICEntry* lookup(const runtimeTypes::klass::ClassDefinition* shape) const noexcept
        {
            if (!shape || count == 0) return nullptr;
            const size_t mask = WIDE_CAPACITY - 1;
            const size_t home = hashShape(shape);
            for (size_t step = 0; step < WIDE_CAPACITY; ++step)
            {
                const size_t idx = (home + step) & mask;
                const MethodICEntry& e = entries[idx];
                if (e.shape == shape) return &e;
                if (e.shape == nullptr) return nullptr;
            }
            return nullptr;
        }

        bool addEntry(const MethodICEntry& entry) noexcept
        {
            if (!entry.shape || count >= WIDE_CAPACITY) return false;
            const size_t mask = WIDE_CAPACITY - 1;
            const size_t home = hashShape(entry.shape);
            for (size_t step = 0; step < WIDE_CAPACITY; ++step)
            {
                const size_t idx = (home + step) & mask;
                MethodICEntry& slot = entries[idx];
                if (slot.shape == entry.shape)
                {
                    slot = entry;
                    return true;
                }
                if (slot.shape == nullptr)
                {
                    slot = entry;
                    ++count;
                    return true;
                }
            }
            return false;
        }

        void invalidate() noexcept
        {
            for (auto& e : entries) e = MethodICEntry{};
            count = 0;
        }

        void clearCachedJitForFunction(const void* evictedJit) noexcept
        {
            if (!evictedJit) return;
            for (auto& e : entries)
            {
                if (e.shape && e.cachedJit == evictedJit) e.cachedJit = nullptr;
            }
        }
    };

    struct MethodInlineCache
    {
        ICState state = ICState::UNINITIALIZED;
        uint8_t entryCount = 0;
        std::array<MethodICEntry, IC_MAX_POLYMORPHIC_ENTRIES> entries{};
        // Phase 2c: lazily allocated when POLY overflows. Null until the next
        // distinct shape arrives; consulted only when state==MEGAMORPHIC.
        std::unique_ptr<WideMethodICTable> wide;

        const MethodICEntry* lookup(const runtimeTypes::klass::ClassDefinition* shape) const
        {
            for (uint8_t i = 0; i < entryCount; ++i)
            {
                if (entries[i].shape == shape)
                {
                    return &entries[i];
                }
            }
            if (wide) return wide->lookup(shape);
            return nullptr;
        }

        bool addEntry(const MethodICEntry& entry)
        {
            // Check for duplicate — shape already cached
            if (lookup(entry.shape) != nullptr)
            {
                return true;  // Already present, no-op
            }

            if (entryCount >= IC_MAX_POLYMORPHIC_ENTRIES)
            {
                // Phase 2c: route to the wide tier instead of capitulating.
                // State remains MEGAMORPHIC so the dispatcher knows to take
                // the wide-probe path, but the entry is preserved and future
                // calls of the same shape still hit a fast cached dispatch.
                state = ICState::MEGAMORPHIC;
                if (!wide) wide = std::make_unique<WideMethodICTable>();
                return wide->addEntry(entry);
            }

            entries[entryCount] = entry;
            ++entryCount;

            if (entryCount == 1)
            {
                state = ICState::MONOMORPHIC;
            }
            else
            {
                state = ICState::POLYMORPHIC;
            }
            return true;
        }
    };

    // ---- Type Feedback for Arithmetic ----

    enum class ObservedType : uint8_t
    {
        NONE   = 0,
        INT    = 1 << 0,
        FLOAT  = 1 << 1,
        STRING = 1 << 2,
        OBJECT = 1 << 3,
        MIXED  = 1 << 4
    };

    inline ObservedType operator|(ObservedType a, ObservedType b)
    {
        return static_cast<ObservedType>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b));
    }

    inline ObservedType operator&(ObservedType a, ObservedType b)
    {
        return static_cast<ObservedType>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b));
    }

    struct TypeFeedback
    {
        ObservedType leftType = ObservedType::NONE;
        ObservedType rightType = ObservedType::NONE;
        uint32_t executionCount = 0;
        bool specialized = false;
    };
}
