#include "UserException.hpp"
#include <utility>
#include "../value/ObjectInstance.hpp"
#include "../value/ValueShim.hpp"

namespace errors
{
    std::string UserException::messageOf(const value::Value& excValue)
    {
        if (value::isAnyString(excValue))
        {
            return std::string(value::asStringView(excValue));
        }
        if (value::isObject(excValue))
        {
            auto objInstance = value::asObject(excValue);
            if (objInstance)
            {
                value::Value message = objInstance->getFieldValue("message");
                if (value::isAnyString(message))
                {
                    return std::string(value::asStringView(message));
                }
            }
        }
        return {};
    }

    UserException::UserException(const value::Value& excValue, const std::string& typeName, const SourceLocation& loc)
        : UserException(excValue, typeName, loc, messageOf(excValue))
    {
    }

    UserException::UserException(const value::Value& excValue, const std::string& typeName, const SourceLocation& loc,
                                 std::string message)
        : ScriptException(describe(typeName, message), loc),
          exceptionValue(excValue),
          exceptionTypeName(typeName),
          detail(std::move(message))
    {
    }

    std::string UserException::describe(const std::string& typeName, const std::string& message)
    {
        std::string text = "User exception thrown: " + typeName;
        if (!message.empty())
        {
            text += ": " + message;
        }
        return text;
    }

    bool UserException::matchesCatchType(const std::string& catchType) const
    {
        // Exact match
        if (exceptionTypeName == catchType)
        {
            return true;
        }

        // Check inheritance: if exception is an ObjectInstance, use isInstanceOf()
        // This properly handles exception hierarchies (e.g., NullPointerException extends Exception)
        if (value::isObject(exceptionValue))
        {
            auto objInstance = value::asObject(exceptionValue);
            if (objInstance)
            {
                return objInstance->isInstanceOf(catchType);
            }
        }

        return false;
    }
}
