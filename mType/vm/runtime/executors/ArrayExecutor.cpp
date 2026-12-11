#include "ArrayExecutor.hpp"
#include <cstddef>
#include <cstdint>
#include <algorithm>
#include <functional>
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassRegistry.hpp"
#include "../../../value/arrays/ArrayFactory.hpp"

namespace vm::runtime
{
    // MYT-319: hot dispatched handlers live in ArrayExecutor.hpp. Only array
    // creation (NEW_ARRAY / NEW_ARRAY_MULTI / buildMultiArray / jagged+nested
    // helpers) and the heavy setNativeArrayElement (with its full
    // ClassRegistry/InterfaceRegistry compat checking) stay here.

    void ArrayExecutor::handleNewArray(const bytecode::BytecodeProgram::Instruction& instr) {
        // Get element type name from constant pool
        const std::string& elementTypeName = context.program->getConstantPool().getString(instr.inlineOperands[0]);

        // Pop array size from stack
        value::Value sizeVal = context.stackManager->pop();
        int64_t size = value::asInt(sizeVal);

        if (size < 0) {
            utils::ErrorLocationHelper::throwError<errors::RuntimeException>(
                context,
                "Array size cannot be negative: " + std::to_string(size)
            );
        }

        value::ValueType elemType = ::types::TypeConversionUtils::stringToValueType(elementTypeName);

        // MYT-606: an array literal of objects passes operand 1 = 1 for plain
        // storage: SoA would copy the elements' fields on store and lose their
        // identity. (jit_new_array never builds SoA either.)
        if (instr.numOperands() >= 2 && instr.inlineOperands[1] == 1) {
            context.stackManager->push(std::make_shared<value::NativeArray>(
                static_cast<size_t>(size), elemType, elementTypeName));
            return;
        }

        // Use ArrayFactory for optimized array creation
        auto classRegistry = environment ? environment->getClassRegistry().get() : nullptr;
        auto array = mType::value::arrays::ArrayFactory::create1DArray(
            static_cast<size_t>(size),
             elemType,
            elementTypeName,
            nullptr,  // ClassDefinition will be resolved by ArrayFactory
            classRegistry
        );

        context.stackManager->push(array);
    }

    void ArrayExecutor::handleNewArrayMulti(const bytecode::BytecodeProgram::Instruction& instr) {
        // Get element type name from constant pool
        const std::string& elementTypeName = context.program->getConstantPool().getString(instr.inlineOperands[0]);
        // Compiler emits: [typeIndex, dimensionCount (total), specifiedDimensions]
        size_t totalDimensions = instr.inlineOperands[1];
        size_t specifiedDimensions = instr.numOperands() > 2 ? instr.inlineOperands[2] : totalDimensions;

        // Pop dimension sizes from stack (in reverse order - last dimension first)
        std::vector<int64_t> dimensions;
        dimensions.reserve(specifiedDimensions);
        for (size_t i = 0; i < specifiedDimensions; ++i) {
            value::Value sizeVal = context.stackManager->pop();
            int64_t size = value::asInt(sizeVal);
            if (size < 0) {
                utils::ErrorLocationHelper::throwError<errors::RuntimeException>(
                    context,
                    "Array dimension size cannot be negative: " + std::to_string(size)
                );
            }
            dimensions.push_back(size);
        }
        std::reverse(dimensions.begin(), dimensions.end());

        auto classRegistry = environment ? environment->getClassRegistry().get() : nullptr;
        value::Value result = buildMultiArray(classRegistry, elementTypeName, dimensions, totalDimensions,
                                              multiArrayPlainStorage(instr));
        context.stackManager->push(result);
    }

    // MYT-146: pure-factory entry point - used by both handleNewArrayMulti and
    // VirtualMachine::createMultiArrayFromJit.
    value::Value ArrayExecutor::buildMultiArray(
        environment::registry::ClassRegistry* classRegistry,
        const std::string& elementTypeName,
        const std::vector<int64_t>& dimensions,
        size_t totalDimensions,
        bool plainStorage)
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
        // "Array", so the whole array answered as Array[]. They are built
        // directly: ArrayFactory would strip `<...>` from a "Bx<Num>[]" name
        // and resolve Bx's class (SoA storage), which these levels never use.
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
                    if (plainStorage) {
                        return std::make_shared<value::NativeArray>(currentDimSize, elemType, elementTypeName);
                    }
                    return mType::value::arrays::ArrayFactory::create1DArray(
                        currentDimSize, elemType, elementTypeName, nullptr, classRegistry);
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
            utils::ErrorLocationHelper::throwError<errors::TypeException>(context, mismatch);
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
