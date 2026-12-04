#include "JitHelpers.hpp"
#include "ic/InlineCacheTable.hpp"
#include "../../value/ValueShim.hpp"
#include "../../errors/AccessViolationException.hpp"
#include "../../errors/NullPointerException.hpp"
#include "../runtime/utils/NullCheckUtils.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../../environment/registry/ClassRegistry.hpp"
#include "../../environment/Environment.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../value/ValueObject.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>

namespace vm::jit
{
    // Shape-guard helper. Extracts the raw ClassDefinition pointer from a
    // receiver, handling both ObjectInstance (including STACK_OBJECT — same
    // ClassDef offset) and ValueObject variants. Returns nullptr for other
    // variants so the guard mismatches and the inlined site falls back to
    // jit_call_method_ic. Keeping the shared_ptr layout behind this helper
    // avoids baking MSVC control-block internals into emitted code.
    const void* jit_extract_classdef(const value::Value* receiver)
    {
        if (!receiver) return nullptr;
        if (value::isAnyObject(*receiver))
        {
            auto* raw = value::asObjectInstanceRaw(*receiver);
            return raw ? raw->getClassDefinition().get() : nullptr;
        }
        if (value::isValueObject(*receiver))
        {
            const auto& valueObj = value::asValueObject(*receiver);
            return valueObj ? valueObj->getClassDefinition().get() : nullptr;
        }
        return nullptr;
    }

    const value::Value* jit_field_data_const(const value::Value* receiver) noexcept
    {
        if (!receiver) return nullptr;
        if (value::isAnyObject(*receiver))
        {
            auto* raw = value::asObjectInstanceRaw(*receiver);
            if (!raw) return nullptr;
            if (!raw->hasFieldVector()) return nullptr;
            return &raw->getFieldByIndex(0);
        }
        if (value::isValueObject(*receiver))
        {
            const auto& vobj = value::asValueObject(*receiver);
            if (!vobj || vobj->getFieldCount() == 0) return nullptr;
            return &vobj->getFieldByIndex(0);
        }
        return nullptr;
    }

    // Inline-IC SET fast path; thin wrapper around ObjectInstance::setFieldByIndex
    // preserving the full write-barrier sequence (oldPtr decref, cycle-root mark,
    // fieldValues map sync) while skipping IC lookup and name resolution.
    // The emitter gates on MONOMORPHIC + non-value-class. Anything unexpected
    // at runtime signals via a false return so the caller jumps to the slow
    // path (jit_set_field_ic).
    bool jit_field_set_at(value::Value* destSlot,
                          const value::Value* receiverSlot,
                          size_t fieldIndex,
                          const value::Value* newValue) noexcept
    {
        if (!destSlot || !receiverSlot || !newValue) return false;
        if (!value::isAnyObject(*receiverSlot)) return false;
        auto* raw = value::asObjectInstanceRaw(*receiverSlot);
        if (!raw) return false;
        // Pin `raw` before any operation that could overwrite *destSlot. When
        // destSlot == receiverSlot (the common case — emitter passes the same
        // pointer for both), writing through destSlot for an OBJECT receiver
        // releases the shared_ptr that holds the only strong ref to this
        // instance and frees the object. Sequencing: touch `raw` first, slot
        // overwrite strictly last.
        if (!raw->hasFieldVector())
            raw->ensureFieldVector();
        const auto& classDef = raw->getClassDefinition();
        if (!classDef || fieldIndex >= classDef->getTotalFieldCount())
            return false;
        raw->setFieldByIndex(fieldIndex, *newValue);
        // Last access to the instance completed above. Mirrors jit_set_field_ic's
        // `*destValue = *newValue` semantics. DO NOT reference `raw` past here —
        // the backing object may be freed.
        *destSlot = *newValue;
        return true;
    }
}
