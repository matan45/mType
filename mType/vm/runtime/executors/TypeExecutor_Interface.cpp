#include "TypeExecutor.hpp"
#include <sstream>
#include "../utils/NullCheckUtils.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"
#include "../../../constants/StdlibContract.hpp"

namespace vm::runtime
{
    namespace stdlib = ::constants::stdlib;

    std::string TypeExecutor::valueToString(const value::Value& val) {
        if (value::isInt(val)) {
            return std::to_string(value::asInt(val));
        }
        if (value::isFloat(val)) {
            std::ostringstream oss;
            oss << value::asFloat(val);
            return oss.str();
        }
        if (value::isBool(val)) {
            return value::asBool(val) ? "true" : "false";
        }
        // MYT-317: SSO-aware stringify.
        if (value::isAnyString(val)) {
            return std::string(value::asStringView(val));
        }
        if (utils::isNullValue(val)) {
            return "null";
        }
        if (value::isValueObject(val)) {
            auto obj = value::asValueObject(val);
            if (obj && obj->hasField(stdlib::box::VALUE) && obj->getFieldCount() == 1) {
                return valueToString(obj->getFieldValue(stdlib::box::VALUE));
            }
            return obj ? "<" + obj->getClassName() + ">" : "null";
        }
        // MYT-208: accept STACK_OBJECT alongside OBJECT — `(string) p` on a
        // stack-promoted local should produce the wrapper's "value" field
        // when present, mirroring the OBJECT-tag fallback.
        if (value::isAnyObject(val)) {
            auto* obj = value::asObjectInstanceRaw(val);
            if (obj && obj->getField(stdlib::box::VALUE)) {
                return valueToString(obj->getFieldValue(stdlib::box::VALUE));
            }
        }
        return "<object>";
    }

    std::string TypeExecutor::buildParameterizedName(
        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
        const std::unordered_map<std::string, std::string>& bindings) {
        const auto& declaredParams = classDef->getGenericParameters();
        if (declaredParams.empty()) {
            return classDef->getName();
        }

        // Partial bindings → type-erased fallback (raw base name). Matches
        // backward-compat behavior for instances created via `new Box(...)`
        // without explicit type arguments.
        std::vector<std::string> args;
        args.reserve(declaredParams.size());
        for (const auto& p : declaredParams) {
            auto it = bindings.find(p.name);
            if (it == bindings.end() || it->second.empty()) {
                return classDef->getName();
            }
            args.push_back(it->second);
        }

        // Spacing MUST match ast::GenericType::toString() exactly ("<", ", ",
        // ">") so compiler-emitted target string and runtime-reconstructed
        // receiver string are comparable via raw string equality.
        std::string out = classDef->getName();
        out += "<";
        for (size_t i = 0; i < args.size(); ++i) {
            if (i > 0) out += ", ";
            out += args[i];
        }
        out += ">";
        return out;
    }

    std::string TypeExecutor::reconstructObjectFullType(
        const runtimeTypes::klass::ObjectInstance* obj) {
        if (!obj) {
            return "";
        }
        return buildParameterizedName(obj->getClassDefinition(),
                                      obj->getGenericTypeBindings());
    }

    std::string TypeExecutor::reconstructValueObjectFullType(
        const std::shared_ptr<value::ValueObject>& obj) {
        if (!obj) {
            return "";
        }
        return buildParameterizedName(obj->getClassDefinition(),
                                      obj->getGenericTypeBindings());
    }

    std::string TypeExecutor::reconstructMultiArrayTypeName(const value::Value& val) {
        const value::Value* defaultPtr = nullptr;
        size_t rank = 0;
        if (value::isFlatMultiArray(val)) {
            const auto& arr = value::asFlatMultiArray(val);
            defaultPtr = &arr->getDefaultValue();
            rank = arr->getRank();
        } else if (value::isSparseMultiArray(val)) {
            const auto& arr = value::asSparseMultiArray(val);
            defaultPtr = &arr->getDefaultValue();
            rank = arr->getRank();
        }
        if (!defaultPtr || rank == 0) {
            return "";
        }
        const char* elemName = nullptr;
        switch (defaultPtr->tag()) {
            case value::ValueType::INT:    elemName = "int";    break;
            case value::ValueType::FLOAT:  elemName = "float";  break;
            case value::ValueType::BOOL:   elemName = "bool";   break;
            case value::ValueType::STRING: elemName = "string"; break;
            default: break;
        }
        if (!elemName) {
            return "";
        }
        std::string fullName(elemName);
        fullName.reserve(fullName.size() + rank * 2);
        for (size_t i = 0; i < rank; ++i) {
            fullName += "[]";
        }
        return fullName;
    }
}
