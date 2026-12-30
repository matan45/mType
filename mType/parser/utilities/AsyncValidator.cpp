#include "AsyncValidator.hpp"
#include "../../errors/ParseException.hpp"
#include "../../value/ValueType.hpp"

namespace parser::utilities
{
    using namespace value;

    void AsyncValidator::validateAsyncReturnType(
        const std::shared_ptr<GenericType>& returnType,
        const SourceLocation& location)
    {
        if (!returnType)
        {
            throw errors::ParseException(
                "Async functions must have a return type (expected Promise<T>)",
                location);
        }

        // Check if return type is Promise<T>
        if (!isPromiseType(returnType))
        {
            throw errors::ParseException(
                "Async functions must return Promise<T> type. Found: " + returnType->toString(),
                location);
        }

        // Validate that Promise has exactly one type argument
        const auto& typeArgs = returnType->getTypeArguments();
        if (typeArgs.size() != 1)
        {
            throw errors::ParseException(
                "Promise type must have exactly one type argument: Promise<T>",
                location);
        }
    }

    void AsyncValidator::refuseAsyncBeforeFunction(const TokenStream& tokens)
    {
        using token::TokenType;
        const auto first = tokens.current();
        const bool isAbstract = first.type == TokenType::ABSTRACT;
        const auto async = isAbstract ? tokens.peekAhead(1) : first;
        const auto function = tokens.peekAhead(isAbstract ? 2 : 1);
        if (async.type == TokenType::ASYNC && function.type == TokenType::FUNCTION)
        {
            raiseAsyncBeforeFunction(async.location);
        }
    }

    void AsyncValidator::raiseAsyncBeforeFunction(const SourceLocation& asyncLocation)
    {
        throw errors::ParseException("'async' of a function comes after 'function': 'function async f()'",
                                     asyncLocation);
    }

    bool AsyncValidator::isPromiseType(const std::shared_ptr<GenericType>& type)
    {
        if (!type)
        {
            return false;
        }

        // Check if the base type name is "Promise"
        std::string baseTypeName = type->getBaseTypeName();

        // Check if it's named "Promise"
        return baseTypeName == "Promise";
    }
}
