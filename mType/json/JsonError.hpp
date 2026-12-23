#pragma once
#include <stdexcept>
#include <string>

namespace json
{
    // What is wrong with a JSON text, a JSON file or a value to be written as
    // JSON. JsonNatives turns it into a script exception (RuntimeException),
    // so a script can catch it.
    class JsonError : public std::runtime_error
    {
    public:
        explicit JsonError(const std::string& message) : std::runtime_error(message)
        {
        }
    };
}
