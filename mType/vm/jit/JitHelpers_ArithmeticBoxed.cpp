#include "JitHelpers.hpp"
#include <sstream>
#include <string>
#include "../../errors/RuntimeException.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/StringPool.hpp"
#include "../../value/ValueObject.hpp"
#include "../../value/ValueShim.hpp"
#include "../runtime/utils/CheckedArithmetic.hpp"
#include "../runtime/utils/GenericArithmetic.hpp"

namespace vm::jit
{
    // MYT-254 follow-up: minimal valueToString for the JIT generic-binop
    // string-concat fallback. Mirrors ArithmeticExecutor::valueToString for
    // INT/FLOAT/BOOL/STRING/INTERNED_STRING/NULL/VOID, plus the Int/Float/
    // Bool/String value-class wrappers via field-0 unbox (matches
    // tryReadBoxedField's "single `value` field at index 0" invariant).
    // Custom-toString OBJECT receivers fall through to the throw path;
    // the JIT can't safely re-enter the interpreter for arbitrary toString()
    // dispatch from inside this helper without risking re-entrancy bugs.
    static bool valueToStringForConcat(const value::Value& v, std::string& out)
    {
        if (value::isInt(v))
        {
            out = std::to_string(value::asInt(v));
            return true;
        }
        if (value::isFloat(v))
        {
            std::ostringstream oss;
            oss << value::asFloat(v);
            out = oss.str();
            return true;
        }
        if (value::isBool(v))
        {
            out = value::asBool(v) ? "true" : "false";
            return true;
        }
        // MYT-317: SSO-aware. Folds the three string forms into one branch.
        if (value::isAnyString(v))
        {
            out = std::string(value::asStringView(v));
            return true;
        }
        if (value::isNullType(v))
        {
            out = "null";
            return true;
        }
        if (value::isVoid(v))
        {
            out = "void";
            return true;
        }
        // Boxed primitive wrappers (Int/Float/Bool/String value classes from
        // lib/primitives): single `value` field at index 0 holding the
        // underlying primitive. Recurse on the field — handles `text + i`
        // where i is `Int` and `prefix + flag` where flag is `Bool`.
        if (value::isValueObject(v))
        {
            const auto& vo = value::asValueObject(v);
            if (vo && vo->getFieldCount() > 0)
                return valueToStringForConcat(vo->getFieldByIndex(0), out);
            return false;
        }
        if (value::isAnyObject(v))
        {
            auto* obj = value::asObjectInstanceRaw(v);
            if (obj && obj->hasFieldVector())
                return valueToStringForConcat(obj->getFieldByIndex(0), out);
            return false;
        }
        return false;
    }

    // MYT-609: a generic ADD/SUB/MUL/DIV/MOD in compiled code: the numbers by
    // the interpreter's own core (GenericArithmetic), errors as the pending
    // exception (kJitFault), never thrown through JIT frames.
    static int64_t performGenericBinop(value::Value* result,
                                       const value::Value* left,
                                       const value::Value* right,
                                       vm::runtime::utils::GenericArithmetic::Op op,
                                       JitContext* ctx, uint64_t ip)
    {
        using GenericArithmetic = vm::runtime::utils::GenericArithmetic;
        std::string error;
        switch (GenericArithmetic::apply(op, *left, *right, *result, error))
        {
            case GenericArithmetic::Outcome::Done:
                return kJitOk;
            case GenericArithmetic::Outcome::Error:
                return jit_raise_runtime_message(ctx, ip, error);
            case GenericArithmetic::Outcome::NotNumbers:
                break;
        }
        // MYT-254: string concatenation for ADD with at least one string-like
        // operand, as ArithmeticExecutor::performBinaryOp does it. MYT-609: a
        // String box counts as a string (`stringBox + 1` is "s1" in both tiers).
        // MYT-317: isAnyString covers STRING_INLINE alongside heap STRING.
        if (op == GenericArithmetic::Op::Add)
        {
            value::Value l;
            value::Value r;
            std::string unboxError;
            GenericArithmetic::unbox(*left, l, unboxError, "left");
            GenericArithmetic::unbox(*right, r, unboxError, "right");
            std::string ls, rs;
            if ((value::isAnyString(l) || value::isAnyString(r)) &&
                valueToStringForConcat(l, ls) && valueToStringForConcat(r, rs))
            {
                *result = value::StringPool::getInstance().intern(ls + rs);
                return kJitOk;
            }
        }
        return jit_raise_runtime_message(ctx, ip, "Invalid binary operation");
    }

    int64_t jit_generic_add(value::Value* result, const value::Value* left, const value::Value* right,
                            JitContext* ctx, uint64_t ip)
    {
        return performGenericBinop(result, left, right, vm::runtime::utils::GenericArithmetic::Op::Add, ctx, ip);
    }

    int64_t jit_generic_sub(value::Value* result, const value::Value* left, const value::Value* right,
                            JitContext* ctx, uint64_t ip)
    {
        return performGenericBinop(result, left, right, vm::runtime::utils::GenericArithmetic::Op::Sub, ctx, ip);
    }

    int64_t jit_generic_mul(value::Value* result, const value::Value* left, const value::Value* right,
                            JitContext* ctx, uint64_t ip)
    {
        return performGenericBinop(result, left, right, vm::runtime::utils::GenericArithmetic::Op::Mul, ctx, ip);
    }

    int64_t jit_generic_div(value::Value* result, const value::Value* left, const value::Value* right,
                            JitContext* ctx, uint64_t ip)
    {
        return performGenericBinop(result, left, right, vm::runtime::utils::GenericArithmetic::Op::Div, ctx, ip);
    }

    int64_t jit_generic_mod(value::Value* result, const value::Value* left, const value::Value* right,
                            JitContext* ctx, uint64_t ip)
    {
        return performGenericBinop(result, left, right, vm::runtime::utils::GenericArithmetic::Op::Mod, ctx, ip);
    }
}
