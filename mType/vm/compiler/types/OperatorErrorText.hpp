#pragma once
#include <string>

namespace vm::compiler::types
{
    /**
     * MYT-755: what an operand, a condition or a case label of the wrong type is
     * reported with. The compiler throws these texts, the language server shows them.
     * Two operands that do not fit: TypeValidator::validateBinaryOperation.
     */
    class OperatorErrorText
    {
    public:
        // `symbol` is `-`, `+`, `~`, `++` or `--`.
        static std::string notANumber(const std::string& symbol, const std::string& typeName)
        {
            return "The operand of '" + symbol + "' must be " + (symbol == "~" ? "an int" : "a number") + ", not " +
                   typeName;
        }

        // `symbol` is `!`, `&&` or `||`.
        static std::string logicalOperand(const std::string& symbol)
        {
            return (symbol == "!" ? "The operand of '" : "An operand of '") + symbol + "'";
        }

        // `statement` is `if`, `while`, `do ... while`, `for` or `?:`.
        static std::string conditionOf(const std::string& statement)
        {
            return "The condition of '" + statement + "'";
        }

        // `place` is conditionOf(...).
        static std::string conditionMayBeNull(const std::string& place)
        {
            return place + " may be null. Add a null check, or compare it with 'true'.";
        }

        // `place` is conditionOf(...) or logicalOperand(...).
        static std::string notABool(const std::string& place, const std::string& typeName, bool isObject, bool isPromise)
        {
            const std::string message = place + " must be a bool, not " + typeName + ".";
            if (isPromise)
            {
                return message + " Use 'await' to get its value.";
            }
            return isObject ? message + " Use '!= null' to ask whether it is null." : message;
        }

        static std::string mayBeNull(const std::string& symbol)
        {
            return "Cannot apply '" + symbol + "' to a nullable operand. " +
                   "Add a null check (if (x != null) { ... }) or change the operand's declared type to non-nullable.";
        }

        static std::string notAPromise(const std::string& typeName)
        {
            return "The operand of 'await' must be a Promise, not " + typeName;
        }

        // `keyword` is `switch` or `match`.
        static std::string caseCannotMatch(const std::string& keyword, const std::string& labelType,
                                           const std::string& subjectType)
        {
            return (keyword == "switch" ? "Switch" : "Match") + (" case value of type " + labelType) +
                   " cannot match a " + keyword + " on " + subjectType;
        }
    };
}
