#include "ArrayExecutor.hpp"
#include "../utils/ArrayErrorMessages.hpp"
#include "../utils/TypeArgResolution.hpp"
#include "ObjectExecutor.hpp"
#include "../utils/NullAccessMessages.hpp"
#include "../utils/NullCheckUtils.hpp"
#include <cstddef>
#include <cstdint>
#include <algorithm>
#include <functional>
#include "../../../environment/Environment.hpp"

namespace vm::runtime
{
    // MYT-319: hot dispatched handlers live in ArrayExecutor.hpp. Only array
    // creation (NEW_ARRAY / NEW_ARRAY_MULTI / buildMultiArray / jagged+nested
    // helpers) and the heavy setNativeArrayElement (with its full
    // ClassRegistry/InterfaceRegistry compat checking) stay here.

    void ArrayExecutor::requireFieldAccess(const utils::FieldBinding& field, const std::string& fieldName) const {
        objectExecutor->requireFieldAccess(field, fieldName);
    }

    void ArrayExecutor::throwNotAnArray(const value::Value& receiver) const {
        const auto& instr = context.program->getInstructions()[context.instructionPointer];
        if (utils::isNullValue(receiver)) {
            utils::ErrorLocationHelper::throwUserException(context, environment, "NullPointerException",
                                                           utils::NullAccessMessages::array(instr));
        }
        utils::ErrorLocationHelper::throwUserException(context, environment, "ClassCastException",
                                                       utils::ArrayErrorMessages::notAnArray(instr, receiver));
    }

    void ArrayExecutor::throwRowStore() const {
        utils::ErrorLocationHelper::throwUserException(context, environment, "UnsupportedOperationException",
                                                       utils::ArrayErrorMessages::rowStore());
    }

    void ArrayExecutor::throwNoElementField(const value::NativeArray& array, int64_t index,
                                            const std::string& fieldName, bool isSet) const {
        if (utils::isNullValue(array.getUnchecked(static_cast<size_t>(index)))) {
            utils::ErrorLocationHelper::throwUserException(
                context, environment, "NullPointerException",
                utils::NullAccessMessages::elementField(
                    context.program->getInstructions()[context.instructionPointer], index,
                    array.getElementTypeName(), fieldName, isSet));
        }
        utils::ErrorLocationHelper::throwError<errors::RuntimeException>(
            context, utils::NativeArrayAccess::elementFieldError(isSet, fieldName));
    }

    void ArrayExecutor::handleCheckedArrayGet(const bytecode::BytecodeProgram::Instruction& instr) {
        const int64_t index = value::asInt(context.stackManager->peek());
        handleArrayGet();
        if (utils::isNullValue(context.stackManager->peek())) {
            utils::ErrorLocationHelper::throwUserException(
                context, environment, "NullPointerException",
                utils::NullAccessMessages::unsetElement(
                    index, context.program->getConstantPool().getString(instr.inlineOperands[0])));
        }
    }

    void ArrayExecutor::handleNewArray(const bytecode::BytecodeProgram::Instruction& instr) {
        // Get element type name from constant pool
        const std::string& writtenType = context.program->getConstantPool().getString(instr.inlineOperands[0]);
        std::string storage;
        const bool namesTypeParameter = instr.numOperands() > 1;
        const std::string& elementTypeName = namesTypeParameter
            ? utils::createdElementType(writtenType, context.callStack, storage) : writtenType;

        // Pop array size from stack
        value::Value sizeVal = context.stackManager->pop();
        int64_t size = value::asInt(sizeVal);

        if (size < 0) {
            utils::ErrorLocationHelper::throwUserException(context, environment, "IllegalArgumentException",
                                                           utils::ArrayErrorMessages::negativeSize(size, false));
        }

        value::ValueType elemType = ::types::TypeConversionUtils::stringToValueType(elementTypeName);

        // MYT-655: the array jit_new_array builds: an object slot is null until
        // assigned, whatever the size.
        context.stackManager->push(std::make_shared<value::NativeArray>(
            static_cast<size_t>(size), elemType, elementTypeName));
    }

    void ArrayExecutor::handleNewArrayMulti(const bytecode::BytecodeProgram::Instruction& instr) {
        // Get element type name from constant pool
        const std::string& writtenType = context.program->getConstantPool().getString(instr.inlineOperands[0]);
        std::string storage;
        const std::string& elementTypeName = utils::createdElementType(writtenType, context.callStack, storage);
        // Compiler emits: [typeIndex, dimensionCount (total), specifiedDimensions]
        size_t totalDimensions = instr.inlineOperands[1];
        size_t specifiedDimensions = instr.numOperands() > 2 ? instr.inlineOperands[2] : totalDimensions;

        // Pop dimension sizes from stack (in reverse order - last dimension first)
        std::vector<int64_t> dimensions;
        dimensions.reserve(specifiedDimensions);
        for (size_t i = 0; i < specifiedDimensions; ++i) {
            dimensions.push_back(value::asInt(context.stackManager->pop()));
        }
        std::reverse(dimensions.begin(), dimensions.end());
        for (const int64_t size : dimensions) {
            if (size < 0) {
                utils::ErrorLocationHelper::throwUserException(context, environment, "IllegalArgumentException",
                                                               utils::ArrayErrorMessages::negativeSize(size, true));
            }
        }

        value::Value result = buildMultiArray(elementTypeName, dimensions, totalDimensions);
        context.stackManager->push(result);
    }

    // MYT-146: pure-factory entry point - used by both handleNewArrayMulti and
    // VirtualMachine::createMultiArrayFromJit.
    value::Value ArrayExecutor::buildMultiArray(
        const std::string& elementTypeName,
        const std::vector<int64_t>& dimensions,
        size_t totalDimensions)
    {
        value::ValueType elemType = ::types::TypeConversionUtils::stringToValueType(elementTypeName);
        bool isPrimitive = (elemType == value::ValueType::INT ||
                            elemType == value::ValueType::FLOAT ||
                            elemType == value::ValueType::BOOL ||
                            elemType == value::ValueType::STRING);

        // Pooled primitive multi-dim fast path.
        if (dimensions.size() == totalDimensions && dimensions.size() > 1 && isPrimitive) {
            value::Value defaultValue;
            switch (elemType) {
                case value::ValueType::INT:    defaultValue = static_cast<int64_t>(0); break;
                case value::ValueType::FLOAT:  defaultValue = 0.0; break;
                case value::ValueType::BOOL:   defaultValue = false; break;
                case value::ValueType::STRING: defaultValue = std::string(""); break;
                default:                        defaultValue = nullptr; break;
            }
            std::vector<size_t> sizeDimensions(dimensions.begin(), dimensions.end());
            return value::ArrayPool::getInstance().acquireAdaptive(sizeDimensions, defaultValue);
        }

        // Jagged / object path - nested NativeArray structure.
        // MYT-610: level d holds elements of type `elem` + "[]" x (total - d - 1),
        // so the rows of `new Num[2][3]` are Num[] and the array itself is a
        // Num[][] (isClassOf, casts). Outer and jagged levels used to be named
        // "Array", so the whole array answered as Array[].
        auto levelElementName = [&](size_t dimIndex) {
            std::string name = elementTypeName;
            for (size_t k = dimIndex + 1; k < totalDimensions; ++k) {
                name += "[]";
            }
            return name;
        };
        std::function<std::shared_ptr<value::NativeArray>(size_t)> makeJagged =
            [&](size_t dimIndex) -> std::shared_ptr<value::NativeArray> {
                if (dimIndex >= dimensions.size()) {
                    throw errors::RuntimeException(
                        "Invalid dimension index in jagged array creation");
                }
                const size_t currentDimSize = static_cast<size_t>(dimensions[dimIndex]);
                if (dimIndex == totalDimensions - 1) {
                    return std::make_shared<value::NativeArray>(currentDimSize, elemType, elementTypeName);
                }
                auto level = std::make_shared<value::NativeArray>(
                    currentDimSize, value::ValueType::OBJECT, levelElementName(dimIndex));
                if (dimIndex + 1 < dimensions.size()) {
                    for (size_t i = 0; i < currentDimSize; ++i) {
                        level->set(i, makeJagged(dimIndex + 1));
                    }
                }
                return level;
            };
        return makeJagged(0);
    }

    void ArrayExecutor::setNativeArrayElement(const std::shared_ptr<value::NativeArray>& array, int64_t index, const value::Value& valueToSet) {
        // Bounds check
        utils::ArrayBoundsChecker::checkBounds(context, environment, index, array->size(), "Array");

        // MYT-611: the store's type checks are the rule the JIT shares
        // (utils::NativeArrayAccess::checkStore).
        std::string mismatch;
        if (!utils::NativeArrayAccess::checkStore(*array, static_cast<size_t>(index), valueToSet,
                                                  environment.get(), mismatch)) {
            utils::ErrorLocationHelper::throwUserException(context, environment, "ClassCastException", mismatch);
        }

        // Set element using unchecked access (bounds already verified).
        try {
            array->setUnchecked(static_cast<size_t>(index), valueToSet);
        } catch (const std::runtime_error& e) {
            utils::ErrorLocationHelper::throwError<errors::RuntimeException>(
                context,
                std::string(e.what())
            );
        }
    }
}
