#pragma once

#include <cstdint>
#include <memory>

namespace vm::runtime
{
    struct BytecodeLambda;
    struct SharedStackFrame;
}

namespace gc
{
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
     *
     * An edge stands for an owner that goes when the object it comes from
     * goes. Each owner may be reported once only: one too many frees an object
     * that is in use, one too few only keeps garbage.
     */
    struct GCEdge
    {
        void* object = nullptr;
        const void* bridge = nullptr;
        uint32_t bridgeRefs = 0;  // references to `bridge` this edge belongs to
        // The owner itself when it holds a lambda, or the variables that
        // lambdas share. The collector gets to know those two only when it
        // meets them, so that it costs nothing to make one. Valid while the
        // edge is being reported.
        const std::shared_ptr<vm::runtime::BytecodeLambda>* lambda = nullptr;
        const std::shared_ptr<vm::runtime::SharedStackFrame>* frame = nullptr;
    };

    // A direct owner.
    inline GCEdge edgeTo(const std::shared_ptr<vm::runtime::BytecodeLambda>& lambda)
    {
        GCEdge edge;
        edge.object = lambda.get();
        edge.lambda = &lambda;
        return edge;
    }

    inline GCEdge edgeTo(const std::shared_ptr<vm::runtime::SharedStackFrame>& frame)
    {
        GCEdge edge;
        edge.object = frame.get();
        edge.frame = &frame;
        return edge;
    }
}
