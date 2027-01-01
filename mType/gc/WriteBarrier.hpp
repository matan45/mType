#pragma once

#include <memory>
#include <cstdint>
#include "GCCoordinator.hpp"
#include "GCEdge.hpp"
#include "../value/ValueShim.hpp"

namespace gc
{
    /**
     * @brief Extract raw pointer from a Value
     *
     * Returns the raw pointer if the Value contains a GC-managed type,
     * nullptr otherwise. Hot path: called twice per
     * ObjectInstance::setField, so the dispatch is on v.tag() first so
     * primitives/null/string bail out with a single byte compare.
     */
    inline void* extractPointer(const value::Value& val)
    {
        switch (val.tag())
        {
        case value::ValueType::OBJECT:
            return value::asObject(val).get();
        // MYT-208: stack-promoted ObjectInstance — pool-borrowed raw pointer
        // sharing the OBJECT memory layout. The GC's mark/visit logic treats
        // it the same as an OBJECT root; lifetime is owned by CallFrame's
        // stackObjects array, not refcount.
        case value::ValueType::STACK_OBJECT:
            return val.rawStackObject();
        case value::ValueType::ARRAY:
            if (value::isNativeArray(val))           return value::asNativeArray(val).get();
            if (value::isFlatMultiArray(val))        return value::asFlatMultiArray(val).get();
            if (value::isSparseMultiArray(val))      return value::asSparseMultiArray(val).get();
            return nullptr;
        case value::ValueType::LAMBDA:
            return value::asLambda(val).get();
        case value::ValueType::PROMISE:
            return value::asPromise(val).get();
        default:
            return nullptr;
        }
    }

    /**
     * @brief Write barrier for GC
     *
     * Call this when a reference field is being overwritten.
     * Notifies the GC that the old reference may become garbage.
     *
     * @param coordinator The GC coordinator
     * @param oldRef The old value being replaced (raw pointer)
     * @param newRef The new value being assigned (raw pointer)
     */
    inline void writeBarrier(GCCoordinator& coordinator, void* oldRef, void* newRef)
    {
        // If we're overwriting a reference, the old target's refcount will decrease
        if (oldRef != nullptr && oldRef != newRef)
        {
            coordinator.onRefCountDecrement(oldRef);
        }
    }

    /**
     * @brief Write barrier for Value types
     *
     * Convenience overload that extracts pointers from Value variants.
     */
    inline void writeBarrier(GCCoordinator& coordinator, const value::Value& oldVal, const value::Value& newVal)
    {
        void* oldPtr = extractPointer(oldVal);
        void* newPtr = extractPointer(newVal);
        writeBarrier(coordinator, oldPtr, newPtr);
    }

    // `temporaryCopy`: the Value is a copy made for the visit (array get(i),
    // promise value), which holds one extra bridge reference of its own. A copy
    // whose bridge has no other reference was built from a shared_ptr the
    // container holds directly, so the edge is a direct owner.
    inline GCEdge edgeOf(const value::Value& val, bool temporaryCopy)
    {
        GCEdge edge;
        edge.object = extractPointer(val);
        if (!edge.object || val.tag() == value::ValueType::STACK_OBJECT)
        {
            return edge;  // no bridge: a stack object is not refcounted
        }
        const auto* bridge = val.rawBridge();
        uint32_t refs = bridge ? bridge->refcount() : 0;
        if (temporaryCopy && refs > 0)
        {
            --refs;
        }
        if (bridge && refs > 0)
        {
            edge.bridge = bridge;
            edge.bridgeRefs = refs;
        }
        if (val.tag() == value::ValueType::LAMBDA) edge.lambda = &value::asLambda(val);
        return edge;
    }

    using EdgeCallback = std::function<void(const GCEdge&)>;

    /**
     * @brief Edge visitor used by the cycle collector (see GCEdge)
     */
    void visitEdges(void* object, config::GCObjectType type, const EdgeCallback& callback);

    /**
     * @brief Break all outgoing references from an object
     *
     * Clears all reference fields in the object to break cycles.
     * This allows the shared_ptr refcounts to reach zero.
     * Called by the GC before unregistering cyclic garbage.
     */
    void breakReferences(void* object, config::GCObjectType type);
}
