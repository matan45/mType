#pragma once
#include <cstddef>
#include "../context/ExecutionContext.hpp"
#include "../../../errors/RuntimeException.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"
#include "../utils/NullCheckUtils.hpp"
#include "../utils/NumericCompare.hpp"
#include "../utils/ValueEquality.hpp"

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

        // MYT-611: `==` and `!=` are the rule the JIT shares (utils::valuesEqual /
        // valuesNotEqual in ValueEquality.hpp).
        inline void handleEq() {
            const auto& right = context.stackManager->peekRef(0);
            const auto& left  = context.stackManager->peekRef(1);
            const bool result = utils::valuesEqual(left, right);
            context.stackManager->binaryReplaceTop(result);
        }

        inline void handleNe() {
            const auto& right = context.stackManager->peekRef(0);
            const auto& left  = context.stackManager->peekRef(1);
            const bool result = utils::valuesNotEqual(left, right);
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
