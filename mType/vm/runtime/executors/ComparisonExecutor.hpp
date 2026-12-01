#pragma once
#include <cstddef>
#include "../context/ExecutionContext.hpp"
#include "../../../errors/RuntimeException.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"
#include "../utils/NullCheckUtils.hpp"
#include "../utils/NumericCompare.hpp"

namespace vm::runtime
{
    /**
     * Executes comparison opcodes
     * Handles EQ, NE, LT, GT, LE, GE operations
     *
     * MYT-319: handler bodies live in the header so MSVC v145 (no /GL) can
     * inline them through the dispatch switch's unique_ptr deref.
     */
    class ComparisonExecutor
    {
    public:
        explicit ComparisonExecutor(ExecutionContext& ctx) : context(ctx) {}
        ~ComparisonExecutor() = default;

        // MYT-318: binary-compare handlers below collapse pop+pop+push into a
        // single vector mutation via binaryReplaceTop. Operands are read through
        // peekRef (no copy), the boolean result overwrites the new top in place.

        inline void handleEq() {
            const auto& right = context.stackManager->peekRef(0);
            const auto& left  = context.stackManager->peekRef(1);

            bool result;
            bool leftIsNull = utils::isNullValue(left);
            bool rightIsNull = utils::isNullValue(right);

            if (leftIsNull || rightIsNull) {
                result = (leftIsNull && rightIsNull);
            } else if (value::isValueObject(left) && value::isValueObject(right)) {
                auto leftObj  = value::asValueObject(left);
                auto rightObj = value::asValueObject(right);
                result = leftObj->equals(*rightObj);
            } else if (value::isString(left) && value::isInternedString(right)) {
                result = (value::asInternedString(right) == value::asString(left));
            } else if (value::isInternedString(left) && value::isString(right)) {
                result = (value::asInternedString(left) == value::asString(right));
            } else if (value::isBool(left) && value::isInt(right)) {
                result = (static_cast<int>(value::asBool(left)) == value::asInt(right));
            } else if (value::isInt(left) && value::isBool(right)) {
                result = (value::asInt(left) == static_cast<int>(value::asBool(right)));
            } else {
                result = (left == right);
            }
            context.stackManager->binaryReplaceTop(result);
        }

        inline void handleNe() {
            const auto& right = context.stackManager->peekRef(0);
            const auto& left  = context.stackManager->peekRef(1);

            bool result;
            bool leftIsNull = utils::isNullValue(left);
            bool rightIsNull = utils::isNullValue(right);

            if (leftIsNull || rightIsNull) {
                result = !(leftIsNull && rightIsNull);
            } else if (value::isValueObject(left) && value::isValueObject(right)) {
                auto leftObj  = value::asValueObject(left);
                auto rightObj = value::asValueObject(right);
                result = !leftObj->equals(*rightObj);
            } else if (value::isString(left) && value::isInternedString(right)) {
                result = (value::asInternedString(right) != value::asString(left));
            } else if (value::isInternedString(left) && value::isString(right)) {
                result = (value::asInternedString(left) != value::asString(right));
            } else {
                result = (left != right);
            }
            context.stackManager->binaryReplaceTop(result);
        }

        // Two ints or two floats (boxes unboxed); the JIT's boxed comparisons
        // share utils::orderNumeric (MYT-606). The compiler widens the int
        // side of a mixed int/float comparison, so it never reaches here.
        inline void handleLt() { handleOrder(utils::NumericOrder::LT, "LT requires numeric operands"); }
        inline void handleGt() { handleOrder(utils::NumericOrder::GT, "GT requires numeric operands"); }
        inline void handleLe() { handleOrder(utils::NumericOrder::LE, "LE requires numeric operands"); }
        inline void handleGe() { handleOrder(utils::NumericOrder::GE, "GE requires numeric operands"); }

    private:
        ExecutionContext& context;

        inline void handleOrder(utils::NumericOrder order, const char* nonNumericMessage) {
            const auto result = utils::orderNumeric(context.stackManager->peekRef(1),
                                                    context.stackManager->peekRef(0), order);
            if (!result) {
                throw errors::RuntimeException(nonNumericMessage);
            }
            context.stackManager->binaryReplaceTop(*result);
        }
    };
}
