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
    void visitObjectInstanceReferences(void* object, std::function<void(void*)> callback)
    {
        if (!object) return;

        auto* instance = static_cast<runtimeTypes::klass::ObjectInstance*>(object);
        instance->visitReferences(callback);
    }

    void visitLambdaReferences(void* object, std::function<void(void*)> callback)
    {
        if (!object) return;

        auto* lambda = static_cast<vm::runtime::BytecodeLambda*>(object);

        // Visit captured 'this'
        if (lambda->capturedThis)
        {
            callback(lambda->capturedThis.get());
        }

        // MYT-612: values captured by value when the lambda was created.
        for (const auto& captured : lambda->snapshot)
        {
            void* ptr = extractPointer(captured);
            if (ptr)
            {
                callback(ptr);
            }
        }

        // Visit captured frame locals
        if (lambda->capturedFrame)
        {
            for (const auto& local : lambda->capturedFrame->locals)
            {
                void* ptr = extractPointer(local);
                if (ptr)
                {
                    callback(ptr);
                }
            }

            // Visit parent frames recursively
            auto parentFrame = lambda->capturedFrame->parentFrame;
            while (parentFrame)
            {
                for (const auto& local : parentFrame->locals)
                {
                    void* ptr = extractPointer(local);
                    if (ptr)
                    {
                        callback(ptr);
                    }
                }
                parentFrame = parentFrame->parentFrame;
            }
        }
    }

    void visitNativeArrayReferences(void* object, std::function<void(void*)> callback)
    {
        if (!object) return;

        auto* array = static_cast<value::NativeArray*>(object);

        // Only visit if array can contain object references
        if (array->getElementType() != value::ValueType::OBJECT &&
            array->getElementType() != value::ValueType::VOID)
        {
            return;
        }

        // Visit all elements
        size_t sz = array->size();
        for (size_t i = 0; i < sz; ++i)
        {
            value::Value val = array->get(i);
            void* ptr = extractPointer(val);
            if (ptr)
            {
                callback(ptr);
            }
        }
    }

    void visitFlatMultiArrayReferences(void* object, std::function<void(void*)> callback)
    {
        if (!object) return;

        auto* array = static_cast<value::FlatMultiArray*>(object);

        size_t sz = array->totalSize();
        for (size_t i = 0; i < sz; ++i)
        {
            value::Value val = array->get(i);
            void* ptr = extractPointer(val);
            if (ptr)
            {
                callback(ptr);
            }
        }
    }

    void visitSparseMultiArrayReferences(void* object, std::function<void(void*)> callback)
    {
        if (!object) return;

        auto* array = static_cast<value::SparseMultiArray*>(object);

        size_t sz = array->totalSize();
        for (size_t i = 0; i < sz; ++i)
        {
            value::Value val = array->get(i);
            void* ptr = extractPointer(val);
            if (ptr)
            {
                callback(ptr);
            }
        }
    }

    void visitPromiseReferences(void* object, std::function<void(void*)> callback)
    {
        if (!object) return;

        auto* promise = static_cast<value::PromiseValue*>(object);

        // Visit resolved value if fulfilled
        if (promise->isFulfilled())
        {
            value::Value val = promise->getValue();
            void* ptr = extractPointer(val);
            if (ptr)
            {
                callback(ptr);
            }
        }

        // Visit exception value if rejected
        if (promise->isRejected())
        {
            const value::Value& exVal = promise->getRejection()->exceptionValue;
            void* ptr = extractPointer(exVal);
            if (ptr)
            {
                callback(ptr);
            }
        }
    }

    void visitReferences(void* object, config::GCObjectType type, std::function<void(void*)> callback)
    {
        switch (type)
        {
            case config::GCObjectType::OBJECT_INSTANCE:
                visitObjectInstanceReferences(object, callback);
                break;

            case config::GCObjectType::BYTECODE_LAMBDA:
                visitLambdaReferences(object, callback);
                break;

            case config::GCObjectType::NATIVE_ARRAY:
                visitNativeArrayReferences(object, callback);
                break;

            case config::GCObjectType::FLAT_MULTI_ARRAY:
                visitFlatMultiArrayReferences(object, callback);
                break;

            case config::GCObjectType::SPARSE_MULTI_ARRAY:
                visitSparseMultiArrayReferences(object, callback);
                break;

            case config::GCObjectType::PROMISE_VALUE:
                visitPromiseReferences(object, callback);
                break;

            default:
                break;
        }
    }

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
            {
                auto* lambda = static_cast<vm::runtime::BytecodeLambda*>(object);
                if (lambda->capturedThis)
                {
                    GCEdge direct;
                    direct.object = lambda->capturedThis.get();  // a shared_ptr owner
                    emit(direct);
                }
                for (const auto& captured : lambda->snapshot)
                    emit(edgeOf(captured, false));
                if (lambda->capturedFrame)
                {
                    for (const auto& local : lambda->capturedFrame->locals)
                        emit(edgeOf(local, false));
                    for (auto parent = lambda->capturedFrame->parentFrame; parent; parent = parent->parentFrame)
                        for (const auto& local : parent->locals)
                            emit(edgeOf(local, false));
                }
                break;
            }

            case config::GCObjectType::NATIVE_ARRAY:
            {
                auto* array = static_cast<value::NativeArray*>(object);
                if (array->getElementType() != value::ValueType::OBJECT &&
                    array->getElementType() != value::ValueType::VOID)
                {
                    break;
                }
                const size_t n = array->size();
                for (size_t i = 0; i < n; ++i)
                {
                    value::Value element = array->get(i);  // a copy
                    emit(edgeOf(element, true));
                }
                break;
            }

            case config::GCObjectType::FLAT_MULTI_ARRAY:
            {
                auto* array = static_cast<value::FlatMultiArray*>(object);
                const size_t n = array->totalSize();
                for (size_t i = 0; i < n; ++i)
                {
                    value::Value element = array->get(i);  // a copy
                    emit(edgeOf(element, true));
                }
                break;
            }

            case config::GCObjectType::SPARSE_MULTI_ARRAY:
            {
                auto* array = static_cast<value::SparseMultiArray*>(object);
                const size_t n = array->totalSize();
                for (size_t i = 0; i < n; ++i)
                {
                    value::Value element = array->get(i);  // a copy
                    emit(edgeOf(element, true));
                }
                break;
            }

            case config::GCObjectType::PROMISE_VALUE:
            {
                auto* promise = static_cast<value::PromiseValue*>(object);
                if (promise->isFulfilled())
                {
                    value::Value resolved = promise->getValue();  // a copy
                    emit(edgeOf(resolved, true));
                }
                // Shared while the event loop has yet to report it, or a call
                // to take it: then it is no garbage of this promise.
                if (const auto& rejection = promise->getRejection(); rejection && rejection.use_count() == 1)
                {
                    emit(edgeOf(rejection->exceptionValue, false));
                }
                visitReactions(*promise, emit);
                break;
            }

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
                if (lambda->capturedFrame)
                {
                    lambda->capturedFrame->locals.clear();
                    lambda->capturedFrame->parentFrame.reset();
                }
                break;
            }

            case config::GCObjectType::NATIVE_ARRAY:
            {
                auto* array = static_cast<value::NativeArray*>(object);
                if (array->getElementType() == value::ValueType::OBJECT ||
                    array->getElementType() == value::ValueType::VOID)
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
