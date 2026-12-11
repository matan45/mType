#include "PrimitiveUnbox.hpp"
#include "../../compiler/optimization/PrimitiveMethodOptimizer.hpp"
#include <cassert>
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../errors/RuntimeException.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"
#include "../../../constants/StdlibContract.hpp"

namespace vm::runtime::utils
{
    namespace stdlib = ::constants::stdlib;

    namespace
    {
        int64_t intFromObject(const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& obj)
        {
            if (!obj) {
                throw errors::RuntimeException("Cannot unbox null Int object");
            }
            obj->ensureFieldVector();
            assert(obj->getClassDefinition()->getFieldIndex(stdlib::box::VALUE) == 0
                && "Int class must have 'value' as first field (index 0)");
            const value::Value& fieldValue = obj->getFieldByIndex(0);
            if (!value::isInt(fieldValue)) {
                throw errors::RuntimeException("Int object 'value' field is not an int");
            }
            return value::asInt(fieldValue);
        }

        double floatFromObject(const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& obj)
        {
            if (!obj) {
                throw errors::RuntimeException("Cannot unbox null Float object");
            }
            obj->ensureFieldVector();
            assert(obj->getClassDefinition()->getFieldIndex(stdlib::box::VALUE) == 0
                && "Float class must have 'value' as first field (index 0)");
            const value::Value& fieldValue = obj->getFieldByIndex(0);
            if (!value::isFloat(fieldValue)) {
                throw errors::RuntimeException("Float object 'value' field is not a float");
            }
            return value::asFloat(fieldValue);
        }
    }

    int64_t PrimitiveUnbox::toInt(const value::Value& val)
    {
        // Fast path: already a raw primitive (from lazy re-boxing)
        if (value::isInt(val)) {
            return value::asInt(val);
        }
        if (value::isValueObject(val)) {
            const auto& obj = value::asValueObject(val);  // no shared_ptr copy
            if (!obj) throw errors::RuntimeException("Cannot unbox null Int value object");
            assert(obj->getClassDefinition()->getFieldIndex(stdlib::box::VALUE) == 0
                && "Int value class must have 'value' as first field (index 0)");
            const value::Value& fieldValue = obj->getFieldByIndex(0);
            if (!value::isInt(fieldValue)) {
                throw errors::RuntimeException("Int value object 'value' field is not an int");
            }
            return value::asInt(fieldValue);
        }
        if (value::isObject(val)) {
            return intFromObject(value::asObject(val));
        }
        throw errors::RuntimeException("Cannot unbox Int: unexpected value type");
    }

    std::string PrimitiveUnbox::nullOperandMessage(bytecode::OpCode intrinsic, bool isReceiver)
    {
        const std::string method = compiler::PrimitiveMethodOptimizer::methodNameFor(intrinsic);
        const std::string call = "Cannot call method '" + (method.empty() ? std::string("<unknown>") : method) + "'";
        return isReceiver ? call + " on null object" : call + " with a null argument";
    }

    double PrimitiveUnbox::toFloat(const value::Value& val)
    {
        if (value::isFloat(val)) {
            return value::asFloat(val);
        }
        if (value::isValueObject(val)) {
            const auto& obj = value::asValueObject(val);  // no shared_ptr copy
            if (!obj) throw errors::RuntimeException("Cannot unbox null Float value object");
            assert(obj->getClassDefinition()->getFieldIndex(stdlib::box::VALUE) == 0
                && "Float value class must have 'value' as first field (index 0)");
            const value::Value& fieldValue = obj->getFieldByIndex(0);
            if (!value::isFloat(fieldValue)) {
                throw errors::RuntimeException("Float value object 'value' field is not a float");
            }
            return value::asFloat(fieldValue);
        }
        if (value::isObject(val)) {
            return floatFromObject(value::asObject(val));
        }
        throw errors::RuntimeException("Cannot unbox Float: unexpected value type");
    }
}
