#include "GenericArithmetic.hpp"
#include <cmath>
#include <cstdint>
#include "CheckedArithmetic.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/PrimitiveTypeTag.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"
#include "../../../constants/StdlibContract.hpp"

namespace vm::runtime::utils
{
    namespace stdlib = ::constants::stdlib;

    namespace
    {
        // SECURITY: an unboxed value's variant must match the tag its wrapper
        // advertises; a mutated "value" field would otherwise let arithmetic
        // run on the wrong type.
        bool matchesPrimitiveTag(const value::Value& v, value::PrimitiveTypeTag tag)
        {
            switch (tag)
            {
            case value::PrimitiveTypeTag::INT:
                return value::isInt(v);
            case value::PrimitiveTypeTag::FLOAT:
                return value::isFloat(v);
            case value::PrimitiveTypeTag::BOOL:
                return value::isBool(v);
            case value::PrimitiveTypeTag::STRING:
                // MYT-317: STRING_INLINE is also a string-typed primitive.
                return value::isAnyString(v);
            case value::PrimitiveTypeTag::NONE:
            default:
                return true;
            }
        }

        GenericArithmetic::Outcome applyInts(GenericArithmetic::Op op, int64_t l, int64_t r,
                                             value::Value& result, std::string& error)
        {
            using Op = GenericArithmetic::Op;
            switch (op)
            {
            case Op::Add: result = wrappingAdd64(l, r); break;
            case Op::Sub: result = wrappingSub64(l, r); break;
            case Op::Mul: result = wrappingMul64(l, r); break;
            case Op::Div:
                if (r == 0)
                {
                    error = "Division by zero";
                    return GenericArithmetic::Outcome::Error;
                }
                result = wrappingDiv64(l, r);
                break;
            case Op::Mod:
                if (r == 0)
                {
                    error = "Modulo by zero";
                    return GenericArithmetic::Outcome::Error;
                }
                result = wrappingMod64(l, r);
                break;
            }
            return GenericArithmetic::Outcome::Done;
        }

        GenericArithmetic::Outcome applyFloats(GenericArithmetic::Op op, double l, double r,
                                               value::Value& result, std::string& error)
        {
            using Op = GenericArithmetic::Op;
            switch (op)
            {
            case Op::Add: result = l + r; break;
            case Op::Sub: result = l - r; break;
            case Op::Mul: result = l * r; break;
            case Op::Div:
                if (r == 0.0)
                {
                    error = "Division by zero";
                    return GenericArithmetic::Outcome::Error;
                }
                result = l / r;
                break;
            case Op::Mod:
                if (r == 0.0)
                {
                    error = "Modulo by zero";
                    return GenericArithmetic::Outcome::Error;
                }
                result = std::fmod(l, r);
                break;
            }
            return GenericArithmetic::Outcome::Done;
        }
    }

    const char* GenericArithmetic::opName(Op op)
    {
        switch (op)
        {
        case Op::Add: return "ADD";
        case Op::Sub: return "SUB";
        case Op::Mul: return "MUL";
        case Op::Div: return "DIV";
        case Op::Mod: return "MOD";
        }
        return "ARITHMETIC";
    }

    std::string GenericArithmetic::mixedOperandsMessage(Op op)
    {
        return std::string(opName(op)) + " requires operands of the same numeric type (int and float). "
               "Give the untyped value a type, or convert with (float) or (int).";
    }

    bool GenericArithmetic::unbox(const value::Value& operand, value::Value& out, std::string& error,
                                  const char* side)
    {
        value::PrimitiveTypeTag tag = value::PrimitiveTypeTag::NONE;
        if (value::isAnyObject(operand))
        {
            const auto* obj = value::asObjectInstanceRaw(operand);
            tag = obj->getPrimitiveTag();
            if (tag != value::PrimitiveTypeTag::NONE)
            {
                out = obj->getFieldValue(stdlib::box::VALUE);
            }
        }
        else if (value::isValueObject(operand))
        {
            auto obj = value::asValueObject(operand);
            tag = obj->getPrimitiveTag();
            if (tag != value::PrimitiveTypeTag::NONE)
            {
                out = obj->getFieldValue(stdlib::box::VALUE);
            }
        }
        if (tag == value::PrimitiveTypeTag::NONE)
        {
            out = operand;
            return true;
        }
        if (!matchesPrimitiveTag(out, tag))
        {
            error = std::string("Unboxing tag/value mismatch on ") + side + " operand";
            return false;
        }
        return true;
    }

    GenericArithmetic::Outcome GenericArithmetic::apply(Op op, const value::Value& left, const value::Value& right,
                                                        value::Value& result, std::string& error)
    {
        value::Value l;
        value::Value r;
        if (!unbox(left, l, error, "left") || !unbox(right, r, error, "right"))
        {
            return Outcome::Error;
        }

        if (value::isInt(l) && value::isInt(r))
        {
            return applyInts(op, value::asInt(l), value::asInt(r), result, error);
        }
        if (value::isFloat(l) && value::isFloat(r))
        {
            return applyFloats(op, value::asFloat(l), value::asFloat(r), result, error);
        }
        if ((value::isInt(l) && value::isFloat(r)) || (value::isFloat(l) && value::isInt(r)))
        {
            error = mixedOperandsMessage(op);
            return Outcome::Error;
        }
        return Outcome::NotNumbers;
    }

    bool GenericArithmetic::applyUnary(UnaryOp op, const value::Value& operand, value::Value& result)
    {
        if (value::isInt(operand))
        {
            const int64_t v = value::asInt(operand);
            switch (op)
            {
            case UnaryOp::Neg: result = wrappingNeg64(v); break;
            case UnaryOp::Inc: result = wrappingAdd64(v, 1); break;
            case UnaryOp::Dec: result = wrappingSub64(v, 1); break;
            }
            return true;
        }
        if (value::isFloat(operand))
        {
            const double v = value::asFloat(operand);
            switch (op)
            {
            case UnaryOp::Neg: result = -v; break;
            case UnaryOp::Inc: result = v + 1.0; break;
            case UnaryOp::Dec: result = v - 1.0; break;
            }
            return true;
        }
        return false;
    }

    const char* GenericArithmetic::unaryErrorMessage(UnaryOp op)
    {
        switch (op)
        {
        case UnaryOp::Neg: return "NEG requires numeric value";
        case UnaryOp::Inc: return "INC requires numeric value";
        case UnaryOp::Dec: return "DEC requires numeric value";
        }
        return "NEG requires numeric value";
    }
}
