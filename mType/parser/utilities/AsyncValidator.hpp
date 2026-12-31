#pragma once

#include "../../ast/GenericType.hpp"
#include "../../errors/SourceLocation.hpp"
#include "../ParseContext.hpp"
#include "../TokenStream.hpp"
#include <memory>

namespace parser::utilities
{
    using namespace ast;
    using namespace errors;

    /**
     * @brief Utility class for validating async/await usage in mType
     *
     * Provides validation logic to ensure:
     * - Async functions have Promise<T> return types
     * - Await expressions only appear in async contexts
     * - Type consistency for async operations
     */
    class AsyncValidator
    {
    public:
        /**
         * @brief Validate that a return type is valid for an async function
         *
         * Async functions should return Promise<T> where T is the actual return type.
         * This method checks if the return type follows this convention.
         *
         * @param returnType The return type to validate
         * @param location Source location for error reporting
         * @throws ParseException if return type is not Promise<T>
         */
        static void validateAsyncReturnType(
            const std::shared_ptr<GenericType>& returnType,
            const SourceLocation& location);

        // `await` at `location`, in the code that is being parsed (MYT-699).
        static void requireAwaitAllowed(ParseContext& context, const SourceLocation& location);

        // A member that starts with `async function` (or `abstract async
        // function`) is an error that says where the `async` goes.
        static void refuseAsyncBeforeFunction(const TokenStream& tokens);
        [[noreturn]] static void raiseAsyncBeforeFunction(const SourceLocation& asyncLocation);

        /**
         * @brief Check if a type is a Promise<T> type
         *
         * @param type The type to check
         * @return true if type is Promise<T>, false otherwise
         */
        static bool isPromiseType(const std::shared_ptr<GenericType>& type);
    };
}
