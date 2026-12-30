#include "JitHelpers.hpp"
#include "JitCallArguments.hpp"
#include "JitFieldAccess.hpp"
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
#include "../../value/ValueObject.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../runtime/VirtualMachine.hpp"
#include "../runtime/executors/ArrayExecutor.hpp"
#include "../runtime/utils/FieldBinding.hpp"
#include "../runtime/utils/NativeArrayAccess.hpp"
#include "../runtime/utils/NullAccessMessages.hpp"
#include "../runtime/utils/NullCheckUtils.hpp"
#include "ic/InlineCacheTable.hpp"
#include "../runtime/utils/TypeArgResolution.hpp"

namespace vm::jit
{
    using vm::runtime::utils::FieldBinding;
    using vm::runtime::utils::NativeArrayAccess;

    namespace
    {
        value::Value createArray(int64_t size, const std::string& elementTypeName)
        {
            const value::ValueType elemType = types::TypeConversionUtils::stringToValueType(elementTypeName);
            return std::make_shared<value::NativeArray>(static_cast<size_t>(size), elemType, elementTypeName);
        }

        // Compiled code cannot be unwound, so the error of an array too large
        // for the memory waits, as every other.
        int64_t storeArray(JitContext* ctx, const auto& create)
        {
            try
            {
                create();
                return kJitOk;
            }
            catch (...)
            {
                keepPendingException(ctx);
                return kJitFault;
            }
        }
    }

    int64_t jit_new_array(value::Value* dest, JitContext* ctx,
                          uint32_t typeIndex, int64_t size, uint64_t ip)
    {
        if (size < 0)
            return jit_raise_negative_array_size(ctx, size, ip, /*isDimension=*/0);
        return storeArray(ctx, [&] {
            *dest = createArray(size, ctx->program->getConstantPool().getString(typeIndex));
        });
    }

    // `new T[n]`: an array of what T stands for in the running call.
    int64_t jit_new_array_typeparam(value::Value* dest, JitContext* ctx,
                                    uint32_t typeIndex, int64_t size, uint64_t ip)
    {
        if (size < 0)
            return jit_raise_negative_array_size(ctx, size, ip, /*isDimension=*/0);
        const std::string& writtenType = ctx->program->getConstantPool().getString(typeIndex);
        std::string storage;
        return storeArray(ctx, [&] {
            *dest = createArray(size, ctx->vm ? vm::runtime::utils::createdElementType(
                                                    writtenType, ctx->vm->getCallStack(), storage)
                                              : writtenType);
        });
    }

    // MYT-146: multi-dim array construction. The sizes are the arguments of the
    // call, the first dimension first; the array replaces them.
    int64_t jit_new_array_multi(value::Value* dest, JitContext* ctx,
                                uint32_t typeIndex,
                                uint32_t totalDims,
                                uint32_t specifiedDims,
                                uint64_t ip)
    {
        // MYT-608: errors are stored on ctx->pendingException, never thrown
        // through the JIT frame (which terminated the process).
        JitCallArguments sizes(ctx, specifiedDims);
        if (!ctx->vm)
        {
            raisePendingException(ctx, "JIT: jit_new_array_multi invoked with null VM");
            return kJitFault;
        }

        std::vector<int64_t> dimensions;
        dimensions.reserve(specifiedDims);
        for (uint32_t i = 0; i < specifiedDims; ++i)
        {
            const value::Value& v = ctx->callArgs[i];
            if (!value::isInt(v))
            {
                raisePendingException(ctx, "JIT: jit_new_array_multi expected int64 dimension at slot " +
                                               std::to_string(i));
                return kJitFault;
            }
            const int64_t size = value::asInt(v);
            if (size < 0)
                return jit_raise_negative_array_size(ctx, size, ip, /*isDimension=*/1);
            dimensions.push_back(size);
        }

        return storeArray(ctx, [&] {
            sizes.replaceWith(dest, ctx->vm->createMultiArrayFromJit(typeIndex, dimensions,
                                                                     static_cast<size_t>(totalDims), ctx->program));
        });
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
                return jit_raise_class_cast(ctx, ip, mismatch);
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

    // This site's cached entry for the element's class, or null. An entry is
    // added after the access was checked, and one site has one calling class.
    static const ic::FieldICEntry* cachedElementField(const value::Value* element, JitContext* ctx, uint64_t ip)
    {
        if (!ctx->icTable || !element)
            return nullptr;
        const runtimeTypes::klass::ClassDefinition* shape = nullptr;
        if (value::isAnyObject(*element))
            shape = value::asObjectInstanceRaw(*element)->getClassDefinitionRaw();
        else if (value::isValueObject(*element))
            shape = value::asValueObject(*element)->getClassDefinitionRaw();
        return shape ? ctx->icTable->getFieldIC(ctx->program->siteKey(ip)).lookup(shape) : nullptr;
    }

    static void cacheElementField(const FieldBinding& field, const value::Value* element, JitContext* ctx, uint64_t ip)
    {
        if (!ctx->icTable || !element || field.slot == SIZE_MAX)
            return;
        const auto* shape = value::isAnyObject(*element) ? value::asObjectInstanceRaw(*element)->getClassDefinitionRaw()
                                                         : value::asValueObject(*element)->getClassDefinitionRaw();
        ctx->icTable->getFieldIC(ctx->program->siteKey(ip)).addEntry(shape, field.slot, field.definition->isFinal());
    }

    // The element is null, or holds something without fields.
    static int64_t raiseNoElementField(const value::NativeArray& array, size_t index, const std::string& fieldName,
                                       bool isSet, JitContext* ctx, uint64_t ip)
    {
        if (vm::runtime::utils::isNullValue(array.getUnchecked(index)))
            return jit_raise_null_pointer(ctx, ip, vm::runtime::utils::NullAccessMessages::elementField(
                ctx->program->getInstructions()[ip], static_cast<int64_t>(index), array.getElementTypeName(),
                fieldName, isSet));
        return jit_raise_runtime_message(ctx, ip, NativeArrayAccess::elementFieldError(isSet, fieldName));
    }

    // The field of the element, with nothing cached for its class yet.
    static int64_t getUncachedElementField(value::Value* dest, const value::NativeArray& arr, size_t index,
                                           const std::string& fieldName, JitContext* ctx, uint64_t ip)
    {
        try
        {
            value::Value field;
            const auto* declaringClass = FieldBinding::declaringClass(*ctx->program, ctx->program->getInstructions()[ip]);
            const auto check = [&](const FieldBinding& binding) {
                JitFieldAccess::requireAccess(binding, fieldName, ctx, ip);
                cacheElementField(binding, arr.peekUnchecked(index), ctx, ip);
            };
            if (!NativeArrayAccess::getElementField(arr, index, fieldName, declaringClass, check, field))
                return raiseNoElementField(arr, index, fieldName, false, ctx, ip);
            *dest = std::move(field);
            return kJitOk;
        }
        catch (...)
        {
            keepPendingException(ctx);
            return kJitFault;
        }
    }

    static int64_t setUncachedElementField(value::NativeArray& arr, size_t index, const std::string& fieldName,
                                           const value::Value& newValue, JitContext* ctx, uint64_t ip)
    {
        try
        {
            const auto* declaringClass = FieldBinding::declaringClass(*ctx->program, ctx->program->getInstructions()[ip]);
            const auto check = [&](const FieldBinding& binding, bool reassignsFinal) {
                JitFieldAccess::requireStore(binding, fieldName, reassignsFinal, ctx, ip);
                cacheElementField(binding, arr.peekUnchecked(index), ctx, ip);
            };
            if (!NativeArrayAccess::setElementField(arr, index, fieldName, declaringClass, check, newValue))
                return raiseNoElementField(arr, index, fieldName, true, ctx, ip);
            return kJitOk;
        }
        catch (...)
        {
            keepPendingException(ctx);
            return kJitFault;
        }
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
        const value::Value* element = arr->peekUnchecked(static_cast<size_t>(index));
        const auto* entry = cachedElementField(element, ctx, ip);
        if (!entry)
            return getUncachedElementField(dest, *arr, static_cast<size_t>(index),
                                           prog->getConstantPool().getString(fieldNameIndex), ctx, ip);
        // Read before the store: `dest` may be the array's own operand.
        value::Value field;
        if (value::isValueObject(*element))
        {
            field = value::asValueObject(*element)->getFieldByIndex(entry->fieldIndex);
        }
        else
        {
            auto& instance = *value::asObjectInstanceRaw(*element);
            if (!instance.hasFieldVector())
                instance.ensureFieldVector();
            field = instance.getFieldByIndex(entry->fieldIndex);
        }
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
        const value::Value* element = arr->peekUnchecked(static_cast<size_t>(index));
        const auto* entry = cachedElementField(element, ctx, ip);
        if (!entry || entry->isFinal)  // a final field: every store is checked
            return setUncachedElementField(*arr, static_cast<size_t>(index),
                                           prog->getConstantPool().getString(fieldNameIndex), *newValue, ctx, ip);
        if (value::isValueObject(*element))
        {
            NativeArrayAccess::writableElement(*arr, static_cast<size_t>(index))
                .setFieldByIndex(entry->fieldIndex, *newValue);
            return kJitOk;
        }
        // Holds the element, as setElementField does: the store may drop the
        // last reference to what keeps it.
        const value::Value held = *element;
        auto& instance = *value::asObjectInstanceRaw(held);
        if (!instance.hasFieldVector())
            instance.ensureFieldVector();
        instance.setFieldByIndex(entry->fieldIndex, *newValue);
        return kJitOk;
    }
}
