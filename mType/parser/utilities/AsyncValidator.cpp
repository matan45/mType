#include "AsyncValidator.hpp"
#include "../../errors/ParseException.hpp"
#include "../../value/ValueType.hpp"
#include <string>

namespace parser::utilities
{
    using namespace value;

    namespace
    {
        // What stands around an `await` that has no place there, and what to do.
        const char* misplacedAwaitIn(AwaitPlace place)
        {
            switch (place)
            {
            case AwaitPlace::Function:
                return "this function is not async. Write 'function async', or wait with blockOn(promise)";
            case AwaitPlace::Method:
                return "this method is not async. Write 'function async', or wait with blockOn(promise)";
            case AwaitPlace::Lambda:
                return "this lambda is not async. Write 'async' in front of it, or wait with blockOn(promise)";
            case AwaitPlace::Constructor:
                return "a constructor cannot be async. Await before you create the object, "
                       "or wait with blockOn(promise)";
            case AwaitPlace::FieldInitializer:
                return "a field initializer cannot be async. Wait with blockOn(promise)";
            default:
                return nullptr; // it may wait there
            }
        }
    }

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

    void AsyncValidator::requireAwaitAllowed(ParseContext& context, const SourceLocation& location)
    {
        if (const char* where = misplacedAwaitIn(context.getContextState().getAwaitPlace()))
        {
            context.refuseAwait(errors::MisplacedAwaitException(
                std::string("'await' can only be used inside async functions or at the top level: ") + where, location));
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
