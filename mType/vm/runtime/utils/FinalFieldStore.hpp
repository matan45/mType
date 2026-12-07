#pragma once
#include <cstddef>
#include <string>
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/FieldDefinition.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueType.hpp"

namespace vm::runtime::utils::finalField
{
    /**
     * MYT-632: a final instance field takes one store, the one that finds it
     * unassigned (VOID), which is its constructor's. A static final field
     * takes one store until it is initialized.
     *
     * The interpreter's SET_FIELD always checked this. The inline-cache routes
     * did not: the IC miss and hit paths of both tiers, SET_FIELD_CACHED and
     * the JIT's inlined store wrote the field whatever it held. They now go
     * through these functions, and a site that stores a final field is never
     * promoted to SET_FIELD_CACHED or inlined by the JIT (its IC entry carries
     * FieldICEntry::isFinal).
     *
     * The compiler rejects a store outside a constructor of the declaring
     * class (FieldStoreCheck::checkFinal), so at run time this catches a
     * second store made by the constructor itself. INLINE_SET_FIELD (the
     * interpreter's handleInlineSetFieldIC) does not check: it only replaces
     * a call to a trivial setter method, and a method cannot store a final
     * field. In JIT code it takes jit_set_field_ic like SET_FIELD.
     */

    // True when `instance.<fieldName> = v` would replace a final field's value.
    inline bool storeWouldReassign(const runtimeTypes::klass::ObjectInstance& instance,
                                   const runtimeTypes::klass::FieldDefinition& field,
                                   const std::string& fieldName)
    {
        if (!field.isFinal())
        {
            return false;
        }
        if (field.isStatic())
        {
            return field.isInitialized();
        }
        const size_t index = instance.getClassDefinitionRaw()->getFieldIndex(fieldName);
        return index != SIZE_MAX && !value::isVoid(instance.getFieldByIndex(index));
    }

    // The same, for a cached final entry whose slot is known.
    inline bool slotAssigned(const runtimeTypes::klass::ObjectInstance& instance, size_t fieldIndex)
    {
        return !value::isVoid(instance.getFieldByIndex(fieldIndex));
    }

    inline std::string message(const std::string& fieldName)
    {
        return "Cannot assign to final field '" + fieldName + "'";
    }
}
