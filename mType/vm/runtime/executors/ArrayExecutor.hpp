#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "../context/ExecutionContext.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../errors/RuntimeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../value/NativeArray.hpp"
#include "../../../value/ArrayPool.hpp"
#include "../../../value/FlatMultiArray.hpp"
#include "../../../value/SparseMultiArray.hpp"
#include "../../../value/ValueShim.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../utils/ErrorLocationHelper.hpp"
#include "../utils/ArrayBoundsChecker.hpp"
#include "../utils/FinalFieldStore.hpp"
#include "../utils/NativeArrayAccess.hpp"

namespace vm::runtime
{
    class ObjectExecutor;

    /**
     * Executes array-related opcodes
     * Handles NEW_ARRAY, NEW_ARRAY_MULTI, ARRAY_GET, ARRAY_SET, ARRAY_LENGTH
     * Manages single and multi-dimensional array creation, access, and manipulation
     *
     * MYT-319: hot dispatched handlers (GET / SET / LENGTH + their _LOCAL fused
     * forms, plus element field GET/SET) are inlined in the header so MSVC v145
     * (no /GL) can inline them through the dispatch switch. Array creation
     * (NEW_ARRAY / NEW_ARRAY_MULTI / buildMultiArray) and the heavy element
     * setter (setNativeArrayElement, with its full type-compat checking) stay
     * in the .cpp — they only fire once per array creation / object-array-write, not per
     * loop iteration.
     */
    class ArrayExecutor
    {
    public:
        ArrayExecutor(ExecutionContext& ctx,
                      std::shared_ptr<environment::Environment> env)
            : context(ctx), environment(std::move(env)) {}
        ~ArrayExecutor() = default;

        // Decides whether the running code may access an element's field.
        void setObjectExecutor(ObjectExecutor* executor) { objectExecutor = executor; }

        // Out-of-line: creation paths.
        void handleNewArray(const bytecode::BytecodeProgram::Instruction& instr);
        void handleNewArrayMulti(const bytecode::BytecodeProgram::Instruction& instr);

        inline void handleArrayGet() {
            // Pop index from stack
            value::Value indexVal = context.stackManager->pop();
            int64_t index = value::asInt(indexVal);

            // Pop array from stack
            value::Value arrayVal = context.stackManager->pop();

            if (value::isNativeArray(arrayVal)) {
                getNativeArrayElement(value::asNativeArray(arrayVal), index);
                return;
            }
            if (value::isFlatMultiArray(arrayVal)) {
                getFlatMultiArrayElement(value::asFlatMultiArray(arrayVal), index);
                return;
            }
            if (value::isSparseMultiArray(arrayVal)) {
                getSparseMultiArrayElement(value::asSparseMultiArray(arrayVal), index);
                return;
            }

            throwNotAnArray(arrayVal, "ARRAY_GET");
        }

        // MYT-749: ARRAY_GET with an operand, the element type: the element must have been set.
        void handleCheckedArrayGet(const bytecode::BytecodeProgram::Instruction& instr);

        inline void handleArraySet() {
            value::Value valueToSet = context.stackManager->pop();
            value::Value indexVal = context.stackManager->pop();
            int64_t index = value::asInt(indexVal);
            value::Value arrayVal = context.stackManager->pop();

            if (value::isNativeArray(arrayVal)) {
                setNativeArrayElement(value::asNativeArray(arrayVal), index, valueToSet);
                return;
            }
            if (value::isFlatMultiArray(arrayVal)) {
                setFlatMultiArrayElement(value::asFlatMultiArray(arrayVal), index, valueToSet);
                return;
            }
            if (value::isSparseMultiArray(arrayVal)) {
                setSparseMultiArrayElement(value::asSparseMultiArray(arrayVal), index, valueToSet);
                return;
            }

            throwNotAnArray(arrayVal, "ARRAY_SET");
        }

        inline void handleArrayLength() {
            value::Value arrayVal = context.stackManager->pop();

            if (value::isNativeArray(arrayVal)) {
                const auto& array = value::asNativeArray(arrayVal);
                int64_t length = static_cast<int64_t>(array->size());
                context.stackManager->push(length);
                return;
            }
            if (value::isFlatMultiArray(arrayVal)) {
                const auto& flatArray = value::asFlatMultiArray(arrayVal);
                int64_t length = static_cast<int64_t>(flatArray->size());
                context.stackManager->push(length);
                return;
            }
            if (value::isSparseMultiArray(arrayVal)) {
                const auto& sparseArray = value::asSparseMultiArray(arrayVal);
                int64_t length = static_cast<int64_t>(sparseArray->size());
                context.stackManager->push(length);
                return;
            }

            throwNotAnArray(arrayVal, "ARRAY_LENGTH");
        }

        // MYT-146: shared multi-dim factory usable from the interpreter executor
        // and from JIT runtime helpers. Takes pre-popped dimension sizes so it is
        // independent of any ExecutionContext.
        static value::Value buildMultiArray(
            const std::string& elementTypeName,
            const std::vector<int64_t>& dimensions,
            size_t totalDimensions);

        // array[index].field in one instruction
        inline void handleArrayGetField(const bytecode::BytecodeProgram::Instruction& instr) {
            // Get field name from constant pool
            const std::string& fieldName = context.program->getConstantPool().getString(instr.inlineOperands[0]);

            // Pop index from stack
            value::Value indexVal = context.stackManager->pop();
            int64_t index = value::asInt(indexVal);

            // Pop array from stack
            value::Value arrayVal = context.stackManager->pop();
            if (!value::isNativeArray(arrayVal)) throwNotAnArray(arrayVal, bytecode::getOpCodeName(instr.opcode));
            const auto& array = value::asNativeArray(arrayVal);

            utils::ArrayBoundsChecker::checkBounds(context, environment, index, array->size(), "Array");

            size_t arrayIndex = static_cast<size_t>(index);

            // MYT-611: the rule the JIT shares.
            value::Value fieldValue;
            if (!utils::NativeArrayAccess::getElementField(
                    *array, arrayIndex, fieldName,
                    utils::FieldBinding::declaringClass(*context.program, instr),
                    [&](const utils::FieldBinding& field) {
                        if (!field.isPublic()) requireFieldAccess(field, fieldName);
                    },
                    fieldValue)) {
                throwNoElementField(array->getUnchecked(arrayIndex), fieldName, false);
            }
            context.stackManager->push(std::move(fieldValue));
        }

        inline void handleArraySetField(const bytecode::BytecodeProgram::Instruction& instr) {
            // Get field name from constant pool
            const std::string& fieldName = context.program->getConstantPool().getString(instr.inlineOperands[0]);

            value::Value valueToSet = context.stackManager->pop();
            value::Value indexVal = context.stackManager->pop();
            int64_t index = value::asInt(indexVal);
            value::Value arrayVal = context.stackManager->pop();
            if (!value::isNativeArray(arrayVal)) throwNotAnArray(arrayVal, bytecode::getOpCodeName(instr.opcode));
            const auto& array = value::asNativeArray(arrayVal);

            utils::ArrayBoundsChecker::checkBounds(context, environment, index, array->size(), "Array");

            size_t arrayIndex = static_cast<size_t>(index);

            // MYT-611: the rule the JIT shares (a value object is written back).
            if (!utils::NativeArrayAccess::setElementField(
                    *array, arrayIndex, fieldName,
                    utils::FieldBinding::declaringClass(*context.program, instr),
                    [&](const utils::FieldBinding& field, bool reassignsFinal) {
                        if (reassignsFinal) {
                            utils::ErrorLocationHelper::throwRuntimeError(context, utils::finalField::message(fieldName));
                        }
                        if (!field.isPublic()) requireFieldAccess(field, fieldName);
                    },
                    valueToSet)) {
                throwNoElementField(array->getUnchecked(arrayIndex), fieldName, true);
            }
        }

        // Fused local-array operation (read array from local, skip stack copy)
        inline void handleArrayLengthLocal(const bytecode::BytecodeProgram::Instruction& instr) {
            // MYT-622: peekLocal, not the raw stack slot: a lambda may have
            // assigned the array variable, and that store is in the shared frame.
            const value::Value& arrayVal = context.peekLocal(instr.inlineOperands[0]);

            // Match handleArrayLength's dispatch.
            if (value::isNativeArray(arrayVal)) {
                const auto& array = value::asNativeArray(arrayVal);
                context.stackManager->push(static_cast<int64_t>(array->size()));
                return;
            }
            if (value::isFlatMultiArray(arrayVal)) {
                const auto& array = value::asFlatMultiArray(arrayVal);
                context.stackManager->push(static_cast<int64_t>(array->size()));
                return;
            }
            if (value::isSparseMultiArray(arrayVal)) {
                const auto& array = value::asSparseMultiArray(arrayVal);
                context.stackManager->push(static_cast<int64_t>(array->size()));
                return;
            }
            throwNotAnArray(arrayVal, "ARRAY_LENGTH_LOCAL");
        }

    private:
        ExecutionContext& context;
        std::shared_ptr<environment::Environment> environment;
        ObjectExecutor* objectExecutor = nullptr;

        // Throws when the running code may not access a private or protected
        // field, as for GET_FIELD on the element.
        void requireFieldAccess(const utils::FieldBinding& field, const std::string& fieldName) const;

        // The errors of an instruction whose array, or whose element, is null
        // (NullPointerException) or something else that has no such member.
        [[noreturn]] void throwNotAnArray(const value::Value& receiver, const std::string& opName) const;
        [[noreturn]] void throwNoElementField(const value::Value& element, const std::string& fieldName,
                                              bool isSet) const;

        // Inlined helpers for the hot GET/SET dispatch paths.
        inline void getNativeArrayElement(const std::shared_ptr<value::NativeArray>& array, int64_t index) {
            utils::ArrayBoundsChecker::checkBounds(context, environment, index, array->size(), "Array");

            // Bounds already verified. MYT-611: a value object element is
            // copied on the way out (utils::NativeArrayAccess, shared with the JIT).
            context.stackManager->push(utils::NativeArrayAccess::loadElement(*array, static_cast<size_t>(index)));
        }

        inline void getFlatMultiArrayElement(const std::shared_ptr<value::FlatMultiArray>& flatArray, int64_t index) {
            utils::ArrayBoundsChecker::checkBounds(context, environment, index, flatArray->size(), "FlatMultiArray");

            // For multi-dimensional arrays, return sub-array; for 1D, return element.
            if (flatArray->getRank() > 1) {
                context.stackManager->push(value::Value(flatArray->getSubArray(static_cast<size_t>(index))));
            } else {
                context.stackManager->push(flatArray->get(static_cast<size_t>(index)));
            }
        }

        inline void getSparseMultiArrayElement(const std::shared_ptr<value::SparseMultiArray>& sparseArray, int64_t index) {
            utils::ArrayBoundsChecker::checkBounds(context, environment, index, sparseArray->size(), "SparseMultiArray");

            if (sparseArray->getRank() > 1) {
                context.stackManager->push(value::Value(sparseArray->getSubArray(static_cast<size_t>(index))));
            } else {
                std::vector<size_t> indices = {static_cast<size_t>(index)};
                context.stackManager->push(sparseArray->get(indices));
            }
        }

        // Out-of-line: setNativeArrayElement is heavy (~150L type-compat checking
        // pulls in ClassRegistry/InterfaceRegistry — keep in .cpp).
        void setNativeArrayElement(const std::shared_ptr<value::NativeArray>& array, int64_t index, const value::Value& valueToSet);

        inline void setFlatMultiArrayElement(const std::shared_ptr<value::FlatMultiArray>& flatArray, int64_t index, const value::Value& valueToSet) {
            utils::ArrayBoundsChecker::checkBounds(context, environment, index, flatArray->size(), "FlatMultiArray");

            if (flatArray->getRank() == 1) {
                flatArray->set(static_cast<size_t>(index), valueToSet);
            } else {
                utils::ErrorLocationHelper::throwError<errors::RuntimeException>(
                    context,
                    "Cannot set element in multi-dimensional FlatMultiArray with single index");
            }
        }

        inline void setSparseMultiArrayElement(const std::shared_ptr<value::SparseMultiArray>& sparseArray, int64_t index, const value::Value& valueToSet) {
            utils::ArrayBoundsChecker::checkBounds(context, environment, index, sparseArray->size(), "SparseMultiArray");

            if (sparseArray->getRank() == 1) {
                std::vector<size_t> indices = {static_cast<size_t>(index)};
                sparseArray->set(indices, valueToSet);
            } else {
                utils::ErrorLocationHelper::throwError<errors::RuntimeException>(
                    context,
                    "Cannot set element in multi-dimensional SparseMultiArray with single index");
            }
        }
    };
}
