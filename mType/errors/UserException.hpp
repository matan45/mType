#pragma once
#include "ScriptException.hpp"
#include "../value/ValueType.hpp"
#include <exception>
#include <memory>
#include <optional>
#include <string>
#include <variant>

// Forward declaration to avoid circular dependency
namespace runtimeTypes::klass {
    class ObjectInstance;
}

namespace errors
{
    /**
     * @brief Exception thrown by user code via the 'throw' statement
     *
     * Wraps an mType exception object (e.g., instance of Exception class)
     * Provides stack trace and source location information for debugging
     */
    class UserException : public ScriptException
    {
    private:
        value::Value exceptionValue;  // The actual exception object/value thrown
        std::string exceptionTypeName; // Type name of the exception
        std::string detail; // messageOf(exceptionValue) when it was thrown
        std::optional<SourceLocation> awaitedAt;
        std::exception_ptr engineError;

        /**
         * MYT-608: "User exception thrown: <Type>: <message>". The message is
         * the thrown instance's `message` field (or a string payload), so an
         * uncaught exception says why it was thrown and error fixtures can pin
         * the reason, not just the type.
         */
        static std::string describe(const std::string& typeName, const std::string& message);

        UserException(const value::Value& excValue, const std::string& typeName, const SourceLocation& loc,
                      std::string message);

    public:
        explicit UserException(const value::Value& excValue,
                              const std::string& typeName,
                              const SourceLocation& loc = SourceLocation());

        /** The thrown value's message: its `message` field, a string payload, or "". */
        static std::string messageOf(const value::Value& excValue);

        /**
         * MYT-743: kept from the throw. Read from the object later it was ""
         * for a subclass: an uncaught exception is reported when the classes
         * are gone, and with them the parent's field.
         */
        const std::string& getDetail() const
        {
            return detail;
        }

        const value::Value& getExceptionValue() const
        {
            return exceptionValue;
        }

        const std::string& getExceptionTypeName() const
        {
            return exceptionTypeName;
        }

        /**
         * MYT-743: the `await` that raised it again, for an exception thrown
         * in the awaited code. getLocation() stays the place of the throw.
         */
        void setAwaitedAt(const SourceLocation& place)
        {
            awaitedAt = place;
        }

        /**
         * The error of the engine this exception stands for: an async body
         * that ended with one rejects its promise with a RuntimeException.
         * It is what is reported when nothing catches the exception.
         */
        void setEngineError(std::exception_ptr error) { engineError = std::move(error); }
        const std::exception_ptr& getEngineError() const { return engineError; }

        const std::optional<SourceLocation>& getAwaitedAt() const
        {
            return awaitedAt;
        }

        /**
         * @brief Check if this exception can be caught by a catch block of the given type
         *
         * @param catchType The exception type specified in the catch clause
         * @return true if this exception matches the catch type (including inheritance)
         */
        bool matchesCatchType(const std::string& catchType) const;
    };
}
