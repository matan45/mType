#include "JitHelpers.hpp"
#include <cstddef>
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "../../value/ValueShim.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../value/NativeArray.hpp"
#include "../../value/FlatMultiArray.hpp"
#include "../../value/SparseMultiArray.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../runtime/VirtualMachine.hpp"
#include "../runtime/executors/ArrayExecutor.hpp"
#include "../runtime/utils/FieldBinding.hpp"
#include "../runtime/utils/NativeArrayAccess.hpp"
#include "ic/InlineCacheTable.hpp"

namespace vm::jit
{
    using vm::runtime::utils::FieldBinding;
    using vm::runtime::utils::NativeArrayAccess;

    int64_t jit_new_array(value::Value* dest, JitContext* ctx,
                          uint32_t typeIndex, int64_t size, uint64_t ip)
    {
        if (size < 0)
            return jit_raise_negative_array_size(ctx, size, ip, /*isDimension=*/0);
        const std::string& elementTypeName = ctx->program->getConstantPool().getString(typeIndex);
        value::ValueType elemType = types::TypeConversionUtils::stringToValueType(elementTypeName);
        auto array = std::make_shared<value::NativeArray>(
            static_cast<size_t>(size), elemType, elementTypeName);
        *dest = array;
        return kJitOk;
    }

    // MYT-146: multi-dim array construction. Dimension sizes arrive in
    // ctx->callArgs[0..specifiedDims-1] as raw int64 variants; the emitter
    // marshals them in stack order (receiver-deepest is callArgs[0], matching
    // the interpreter's bottom-to-top dimension order after its reverse).
    int64_t jit_new_array_multi(value::Value* dest, JitContext* ctx,
                                uint32_t typeIndex,
                                uint32_t totalDims,
                                uint32_t specifiedDims,
                                uint64_t ip)
    {
        // MYT-608: errors are stored on ctx->pendingException, never thrown
        // through the JIT frame (which terminated the process).
        if (!ctx->vm)
        {
            ctx->pendingException = std::make_exception_ptr(errors::RuntimeException(
                "JIT: jit_new_array_multi invoked with null VM"));
            return kJitFault;
        }

        std::vector<int64_t> dimensions;
        dimensions.reserve(specifiedDims);
        for (uint32_t i = 0; i < specifiedDims; ++i)
        {
            const value::Value& v = ctx->callArgs[i];
            if (!value::isInt(v))
            {
                ctx->pendingException = std::make_exception_ptr(errors::RuntimeException(
                    "JIT: jit_new_array_multi expected int64 dimension at slot " +
                    std::to_string(i)));
                return kJitFault;
            }
            const int64_t size = value::asInt(v);
            if (size < 0)
                return jit_raise_negative_array_size(ctx, size, ip, /*isDimension=*/1);
            dimensions.push_back(size);
        }

        *dest = ctx->vm->createMultiArrayFromJit(typeIndex, dimensions,
                                                  static_cast<size_t>(totalDims), ctx->program);
        return kJitOk;
    }

    namespace
    {
        // MYT-608: one unsigned compare covers negative indices.
        inline bool inBounds(int64_t index, size_t size)
        {
            return static_cast<uint64_t>(index) < size;
        }

        // MYT-557: rows and elements of multi-dim arrays are read by the one
        // helper reflection's Array.get shares (NativeArrayAccess).
        value::Value multiArrayElement(const std::shared_ptr<value::FlatMultiArray>& multi, int64_t index)
        {
            return NativeArrayAccess::multiArrayElement(multi, static_cast<size_t>(index));
        }

        value::Value multiArrayElement(const std::shared_ptr<value::SparseMultiArray>& multi, int64_t index)
        {
            return NativeArrayAccess::multiArrayElement(multi, static_cast<size_t>(index));
        }
    }

    // MYT-608: every access is bounds-checked like the interpreter's
    // ArrayExecutor. A failure leaves `dest` untouched, stores the
    // interpreter's error on ctx->pendingException (jit_raise_array_error)
    // and returns kJitFault; it used to read past the end (getUnchecked) or
    // throw through the JIT frame.
    int64_t jit_array_get(value::Value* dest, const value::Value* array,
                          int64_t index, JitContext* ctx, uint64_t ip)
    {
        if (value::isNativeArray(*array))
        {
            const auto& arr = value::asNativeArray(*array);
            if (!inBounds(index, arr->size()))
                return jit_raise_array_error(ctx, array, index, ip);
            // MYT-611: a value object element is copied, as in the interpreter.
            *dest = NativeArrayAccess::loadElement(*arr, static_cast<size_t>(index));
            return kJitOk;
        }
        if (value::isFlatMultiArray(*array))
        {
            const auto& flatArray = value::asFlatMultiArray(*array);
            if (!inBounds(index, flatArray->size()))
                return jit_raise_array_error(ctx, array, index, ip);
            *dest = multiArrayElement(flatArray, index);
            return kJitOk;
        }
        if (value::isSparseMultiArray(*array))
        {
            const auto& sparseArray = value::asSparseMultiArray(*array);
            if (!inBounds(index, sparseArray->size()))
                return jit_raise_array_error(ctx, array, index, ip);
            *dest = multiArrayElement(sparseArray, index);
            return kJitOk;
        }
        return jit_raise_array_error(ctx, array, index, ip);
    }

    int64_t jit_array_set(const value::Value* array, int64_t index,
                          const value::Value* newValue, JitContext* ctx, uint64_t ip)
    {
        if (value::isNativeArray(*array))
        {
            const auto& arr = value::asNativeArray(*array);
            if (!inBounds(index, arr->size()))
                return jit_raise_array_error(ctx, array, index, ip);
            // MYT-611: the interpreter's store checks (setNativeArrayElement);
            // a storage error is reported, not thrown through the JIT frame.
            std::string mismatch;
            if (!NativeArrayAccess::checkStore(*arr, static_cast<size_t>(index), *newValue,
                                               ctx->environment, mismatch))
                return jit_raise_type_message(ctx, ip, mismatch);
            try
            {
                arr->setUnchecked(static_cast<size_t>(index), *newValue);
            }
            catch (const std::runtime_error& e)
            {
                return jit_raise_runtime_message(ctx, ip, e.what());
            }
            return kJitOk;
        }
        if (value::isFlatMultiArray(*array))
        {
            const auto& flatArray = value::asFlatMultiArray(*array);
            if (!inBounds(index, flatArray->size()) || flatArray->getRank() != 1)
                return jit_raise_array_error(ctx, array, index, ip);
            flatArray->set(static_cast<size_t>(index), *newValue);
            return kJitOk;
        }
        if (value::isSparseMultiArray(*array))
        {
            const auto& sparseArray = value::asSparseMultiArray(*array);
            if (!inBounds(index, sparseArray->size()) || sparseArray->getRank() != 1)
                return jit_raise_array_error(ctx, array, index, ip);
            std::vector<size_t> indices = {static_cast<size_t>(index)};
            sparseArray->set(indices, *newValue);
            return kJitOk;
        }
        return jit_raise_array_error(ctx, array, index, ip);
    }

    // Level 2: Extract raw int64_t* data pointer for JIT inline access
    int64_t* jit_array_get_raw_int_ptr(const value::Value* array)
    {
        if (!value::isNativeArray(*array))
            throw errors::RuntimeException("ARRAY_GET_RAW_INT_PTR on non-array value");
        const auto& arr = value::asNativeArray(*array);
        return arr->getRawIntData();
    }

    int64_t jit_array_extract_info(const value::Value* array, JitArrayInfo* out,
                                   JitContext* ctx, uint64_t ip)
    {
        if (value::isNativeArray(*array))
        {
            const auto& arr = value::asNativeArray(*array);
            out->data = arr->getRawIntData();
            out->length = static_cast<int64_t>(arr->size());
            return kJitOk;
        }
        // MYT-608: multi-dim arrays have a length but no flat int data, as
        // in the interpreter's ARRAY_LENGTH; this used to throw through the
        // JIT frame.
        out->data = nullptr;
        if (value::isFlatMultiArray(*array))
        {
            out->length = static_cast<int64_t>(value::asFlatMultiArray(*array)->size());
            return kJitOk;
        }
        if (value::isSparseMultiArray(*array))
        {
            out->length = static_cast<int64_t>(value::asSparseMultiArray(*array)->size());
            return kJitOk;
        }
        out->length = 0;
        return jit_raise_array_error(ctx, array, 0, ip);
    }

    // The slot of this site's field in `element`, through the site's field
    // inline cache. SIZE_MAX sends the caller to the shared by-name path: not
    // an object, a static or unknown field, more classes than a cache holds.
    static size_t elementFieldSlot(const value::Value* element, const std::string& fieldName,
                                   const vm::bytecode::BytecodeProgram& prog, JitContext* ctx, uint64_t ip)
    {
        if (!ctx->icTable || !element || !value::isObject(*element))
            return SIZE_MAX;
        auto& instance = *value::asObjectInstanceRaw(*element);
        if (!instance.hasFieldVector())
            instance.ensureFieldVector();
        auto& cache = ctx->icTable->getFieldIC(ip);
        if (const auto* entry = cache.lookup(instance.getClassDefinitionRaw()))
            return entry->fieldIndex;
        if (cache.state == ic::ICState::MEGAMORPHIC)
            return SIZE_MAX;
        const auto* declaringClass = FieldBinding::declaringClass(prog, prog.getInstructions()[ip]);
        const size_t slot = FieldBinding::resolve(instance, fieldName, declaringClass).slot;
        if (slot != SIZE_MAX)
            cache.addEntry(instance.getClassDefinitionRaw(), slot);
        return slot;
    }

    int64_t jit_array_get_field(value::Value* dest, const value::Value* array,
                                int64_t index,
                                const vm::bytecode::BytecodeProgram* prog,
                                uint32_t fieldNameIndex,
                                JitContext* ctx, uint64_t ip)
    {
        if (!value::isNativeArray(*array) ||
            !inBounds(index, value::asNativeArray(*array)->size()))
            return jit_raise_array_error(ctx, array, index, ip);
        // MYT-611: the interpreter's rule (an object or a value
        // object); any other element is its error. This used to cast the
        // element to an object unchecked.
        const auto& arr = value::asNativeArray(*array);
        const std::string& fieldName = prog->getConstantPool().getString(fieldNameIndex);
        const value::Value* element = arr->peekUnchecked(static_cast<size_t>(index));
        const size_t slot = elementFieldSlot(element, fieldName, *prog, ctx, ip);
        value::Value field;
        if (slot != SIZE_MAX)
        {
            // Read before the store: `dest` may be the array's own operand.
            field = value::asObjectInstanceRaw(*element)->getFieldByIndex(slot);
            *dest = std::move(field);
            return kJitOk;
        }
        const auto* declaringClass = FieldBinding::declaringClass(*prog, prog->getInstructions()[ip]);
        if (!NativeArrayAccess::getElementField(*arr, static_cast<size_t>(index), fieldName, declaringClass, field))
            return jit_raise_runtime_message(ctx, ip, NativeArrayAccess::elementFieldError(false, fieldName));
        *dest = std::move(field);
        return kJitOk;
    }

    int64_t jit_array_set_field(const value::Value* array, int64_t index,
                                const value::Value* newValue,
                                const vm::bytecode::BytecodeProgram* prog,
                                uint32_t fieldNameIndex,
                                JitContext* ctx, uint64_t ip)
    {
        if (!value::isNativeArray(*array) ||
            !inBounds(index, value::asNativeArray(*array)->size()))
            return jit_raise_array_error(ctx, array, index, ip);
        const auto& arr = value::asNativeArray(*array);
        const std::string& fieldName = prog->getConstantPool().getString(fieldNameIndex);
        const value::Value* element = arr->peekUnchecked(static_cast<size_t>(index));
        const size_t slot = elementFieldSlot(element, fieldName, *prog, ctx, ip);
        if (slot != SIZE_MAX)
        {
            value::asObjectInstanceRaw(*element)->setFieldByIndex(slot, *newValue);
            return kJitOk;
        }
        const auto* declaringClass = FieldBinding::declaringClass(*prog, prog->getInstructions()[ip]);
        if (!NativeArrayAccess::setElementField(*arr, static_cast<size_t>(index), fieldName, declaringClass, *newValue))
            return jit_raise_runtime_message(ctx, ip, NativeArrayAccess::elementFieldError(true, fieldName));
        return kJitOk;
    }
}
