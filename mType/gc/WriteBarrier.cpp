#include "WriteBarrier.hpp"
#include <cstddef>
#include "../value/ObjectInstance.hpp"
#include "../vm/runtime/context/ExecutionContext.hpp"
#include "../value/NativeArray.hpp"
#include "../value/FlatMultiArray.hpp"
#include "../value/SparseMultiArray.hpp"
#include "../value/PromiseValue.hpp"
#include "../vm/runtime/context/AsyncContinuation.hpp"

namespace gc
{
    namespace
    {
        // What goes on when `promise` settles: a waiting call, tracked itself,
        // or a reaction only the promise owns, which settles another promise.
        void visitReactions(const value::PromiseValue& promise, const EdgeCallback& emit)
        {
            for (const auto& reaction : promise.pendingReactions())
            {
                GCEdge owned;
                if (auto* call = dynamic_cast<vm::runtime::AsyncContinuation*>(reaction.get())) owned.object = call;
                else if (reaction.use_count() == 1) owned.object = reaction->settles();
                emit(owned);
            }
        }

        void visitPromise(const value::PromiseValue& promise, const EdgeCallback& emit)
        {
            if (promise.isFulfilled())
            {
                const value::Value resolved = promise.getValue();  // a copy
                emit(edgeOf(resolved, true));
            }
            // Shared while the event loop has yet to report it, or a call
            // to take it: then it is no garbage of this promise.
            if (const auto& rejection = promise.getRejection(); rejection && rejection.use_count() == 1)
            {
                emit(edgeOf(rejection->exceptionValue, false));
            }
            visitReactions(promise, emit);
        }

        // The frame reports its variables itself: the other lambdas of the
        // same call share it.
        void visitLambda(const vm::runtime::BytecodeLambda& lambda, const EdgeCallback& emit)
        {
            GCEdge self;
            self.object = lambda.capturedThis.get();
            emit(self);
            for (const auto& captured : lambda.snapshot) emit(edgeOf(captured, false));
            emit(edgeTo(lambda.capturedFrame));
            for (const auto& owner : lambda.captureOwners) emit(edgeTo(owner));
        }

        void visitSharedFrame(const vm::runtime::SharedStackFrame& frame, const EdgeCallback& emit)
        {
            for (const auto& local : frame.locals) emit(edgeOf(local, false));
            emit(edgeTo(frame.parentFrame));
        }

        template <typename Array>
        void visitElements(const Array& array, size_t count, const EdgeCallback& emit)
        {
            for (size_t i = 0; i < count; ++i)
            {
                const value::Value element = array.get(i);  // a copy
                emit(edgeOf(element, true));
            }
        }

        bool holdsReferences(const value::NativeArray& array)
        {
            return array.getElementType() == value::ValueType::OBJECT ||
                array.getElementType() == value::ValueType::VOID;
        }
    }

    void visitEdges(void* object, config::GCObjectType type, const EdgeCallback& callback)
    {
        if (!object) return;
        auto emit = [&callback](const GCEdge& edge) {
            if (edge.object) callback(edge);
        };
        switch (type)
        {
            case config::GCObjectType::OBJECT_INSTANCE:
            {
                auto* instance = static_cast<runtimeTypes::klass::ObjectInstance*>(object);
                instance->visitReferenceValues([&emit](const value::Value& v) { emit(edgeOf(v, false)); });
                break;
            }

            case config::GCObjectType::BYTECODE_LAMBDA:
                visitLambda(*static_cast<vm::runtime::BytecodeLambda*>(object), emit);
                break;

            case config::GCObjectType::SHARED_FRAME:
                visitSharedFrame(*static_cast<vm::runtime::SharedStackFrame*>(object), emit);
                break;

            case config::GCObjectType::NATIVE_ARRAY:
            {
                const auto& array = *static_cast<value::NativeArray*>(object);
                if (holdsReferences(array)) visitElements(array, array.size(), emit);
                break;
            }

            case config::GCObjectType::FLAT_MULTI_ARRAY:
            {
                const auto& array = *static_cast<value::FlatMultiArray*>(object);
                visitElements(array, array.totalSize(), emit);
                break;
            }

            case config::GCObjectType::SPARSE_MULTI_ARRAY:
            {
                const auto& array = *static_cast<value::SparseMultiArray*>(object);
                visitElements(array, array.totalSize(), emit);
                break;
            }

            case config::GCObjectType::PROMISE_VALUE:
                visitPromise(*static_cast<value::PromiseValue*>(object), emit);
                break;

            case config::GCObjectType::ASYNC_CONTINUATION:
            {
                static_cast<vm::runtime::AsyncContinuation*>(object)->visitEdges(callback);
                break;
            }

            default:
                break;
        }
    }

    void breakReferences(void* object, config::GCObjectType type)
    {
        if (!object) return;

        switch (type)
        {
            case config::GCObjectType::OBJECT_INSTANCE:
            {
                auto* instance = static_cast<runtimeTypes::klass::ObjectInstance*>(object);
                instance->clearAllFields();
                break;
            }

            case config::GCObjectType::BYTECODE_LAMBDA:
            {
                auto* lambda = static_cast<vm::runtime::BytecodeLambda*>(object);
                lambda->capturedThis.reset();
                lambda->snapshot.clear();  // MYT-612
                // A lambda that is in use may share the frame.
                lambda->capturedFrame.reset();
                lambda->captureOwners.clear();
                break;
            }

            case config::GCObjectType::SHARED_FRAME:
            {
                auto* frame = static_cast<vm::runtime::SharedStackFrame*>(object);
                frame->locals.clear();
                frame->parentFrame.reset();
                break;
            }

            case config::GCObjectType::NATIVE_ARRAY:
            {
                auto* array = static_cast<value::NativeArray*>(object);
                if (holdsReferences(*array))
                {
                    size_t sz = array->size();
                    for (size_t i = 0; i < sz; ++i)
                    {
                        array->set(i, value::Value{std::monostate{}});
                    }
                }
                break;
            }

            case config::GCObjectType::FLAT_MULTI_ARRAY:
            {
                auto* array = static_cast<value::FlatMultiArray*>(object);
                size_t sz = array->totalSize();
                for (size_t i = 0; i < sz; ++i)
                {
                    array->set(i, std::monostate{});
                }
                break;
            }

            case config::GCObjectType::SPARSE_MULTI_ARRAY:
            {
                auto* array = static_cast<value::SparseMultiArray*>(object);
                array->reset();
                break;
            }

            case config::GCObjectType::PROMISE_VALUE:
            {
                auto* promise = static_cast<value::PromiseValue*>(object);
                promise->clearForGC();
                break;
            }

            case config::GCObjectType::ASYNC_CONTINUATION:
            {
                static_cast<vm::runtime::AsyncContinuation*>(object)->clearForGC();
                break;
            }

            default:
                break;
        }
    }
}
