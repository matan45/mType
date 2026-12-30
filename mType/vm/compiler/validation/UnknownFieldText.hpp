#pragma once
#include <string>

namespace vm::compiler::validation
{
    /**
     * What a field that does not exist is reported with when the receiver is
     * not a class (a class has errors::FieldNotFoundException). Shared with
     * the language server.
     */
    class UnknownFieldText
    {
    public:
        static std::string onInterface(const std::string& field, const std::string& interfaceName)
        {
            return "Field '" + field + "' not found: '" + interfaceName + "' is an interface, which has no fields";
        }

        // `bound`: what the type parameter `extends`, "Object" without one.
        static std::string onTypeParameter(const std::string& field, const std::string& typeParameter,
                                           const std::string& bound)
        {
            return "Field '" + field + "' not found on type parameter '" + typeParameter + "' (bound: " + bound + ")";
        }
    };
}
