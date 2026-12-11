#pragma once

#include <memory>
#include <cstdint>
#include "GCCoordinator.hpp"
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
            if (value::isFlatMultiObjectArray(val))  return value::asFlatMultiObjectArray(val).get();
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

    /**
     * @brief Reference visitor for ObjectInstance
     *
     * Visits all GC-managed references held by an ObjectInstance.
     */
    void visitObjectInstanceReferences(void* object, std::function<void(void*)> callback);

    /**
     * @brief Reference visitor for BytecodeLambda
     *
     * Visits all GC-managed references captured by a lambda.
     */
    void visitLambdaReferences(void* object, std::function<void(void*)> callback);

    /**
     * @brief Reference visitor for NativeArray (1D arrays)
     *
     * Visits all GC-managed references held by a NativeArray.
     */
    void visitNativeArrayReferences(void* object, std::function<void(void*)> callback);

    /**
     * @brief Reference visitor for FlatMultiArray (multi-dimensional)
     *
     * Visits all GC-managed references held by a FlatMultiArray.
     */
    void visitFlatMultiArrayReferences(void* object, std::function<void(void*)> callback);

    /**
     * @brief Reference visitor for SparseMultiArray (multi-dimensional sparse)
     *
     * Visits all GC-managed references held by a SparseMultiArray.
     */
    void visitSparseMultiArrayReferences(void* object, std::function<void(void*)> callback);

    /**
     * @brief Reference visitor for PromiseValue
     *
     * Visits all GC-managed references held by a PromiseValue.
     */
    void visitPromiseReferences(void* object, std::function<void(void*)> callback);

    /**
     * @brief Combined reference visitor
     *
     * Determines object type and delegates to appropriate visitor.
     * This is the main entry point for GC reference traversal.
     */
    void visitReferences(void* object, config::GCObjectType type, std::function<void(void*)> callback);

    /**
     * @brief One outgoing reference, with how it is counted
     *
     * A Value holds a heap object through an intrusively counted bridge that
     * owns ONE shared_ptr to it: copying the Value retains the bridge, not the
     * shared_ptr. So the object's shared_ptr use_count counts bridges, while
     * the Values that reach it can be many more (`a.next` and `b.prev` copied
     * from one local share one bridge). The cycle collector must therefore
     * release an object's count once per bridge, and only when every Value of
     * that bridge is an internal edge (CycleDetector, MYT-573). It used to
     * subtract once per Value, which drove live objects to zero and cleared
     * their fields: a doubly linked list lost nodes during iteration.
     *
     * bridge == nullptr marks a direct shared_ptr owner (one use_count unit).
     */
    struct GCEdge
    {
        void* object = nullptr;
        const void* bridge = nullptr;
        uint32_t bridgeRefs = 0;  // references to `bridge` this edge belongs to
    };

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
