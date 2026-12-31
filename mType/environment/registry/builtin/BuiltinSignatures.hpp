#pragma once

#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace environment::registry::builtin
{
    // The signatures of the native functions a script calls by name. They are
    // registered as natives (BuiltinNatives.cpp), which take and return any
    // Value, so nothing else says what a call to one gives. The compiler types
    // such a call from here; the language server shows the signature and types
    // the call the same way. A user function of the same name wins over these.
    // A native whose result depends on its arguments (arraySum, ...) is not
    // listed: its type is only known when it runs.
    struct BuiltinSignature
    {
        std::string_view name;
        std::vector<std::pair<std::string, std::string>> params;  // (type, name)
        std::string_view returnType;
        std::vector<std::string> typeParameters = {};  // what a call infers from its arguments
    };

    inline const std::vector<BuiltinSignature>& builtinSignatures()
    {
        static const std::vector<BuiltinSignature> table = {
            {"print", {{"any", "value"}}, "void"},
            {"hashCode", {{"any", "object"}}, "int"},
            {"__valueHash", {{"any", "value"}}, "int"},
            {"strLength", {{"string", "string"}}, "int"},
            {"parsePrimitive", {{"any", "value"}}, "string"},
            {"compareStrings", {{"string", "a"}, {"string", "b"}}, "int"},
            {"substring", {{"string", "string"}, {"int", "startIndex"}, {"int", "length"}}, "string"},
            {"toUpperCase", {{"string", "string"}}, "string"},
            {"toLowerCase", {{"string", "string"}}, "string"},
            {"indexOf", {{"string", "haystack"}, {"string", "needle"}}, "int"},
            {"sqrt", {{"float", "x"}}, "float"},
            {"sin", {{"float", "x"}}, "float"},
            {"cos", {{"float", "x"}}, "float"},
            {"tan", {{"float", "x"}}, "float"},
            {"asin", {{"float", "x"}}, "float"},
            {"acos", {{"float", "x"}}, "float"},
            {"atan", {{"float", "x"}}, "float"},
            {"atan2", {{"float", "y"}, {"float", "x"}}, "float"},
            {"__random_nextInt", {{"int", "min"}, {"int", "max"}}, "int"},
            {"__random_nextFloat", {{"float", "min"}, {"float", "max"}}, "float"},
            {"delay", {{"int", "ms"}}, "Promise<void>"},
            {"delayReject", {{"int", "ms"}, {"Exception", "exception"}}, "Promise<void>"},
            {"blockOn", {{"Promise<T>", "promise"}}, "T", {"T"}},
        };
        return table;
    }

    inline const BuiltinSignature* findBuiltinSignature(std::string_view name)
    {
        for (const auto& builtin : builtinSignatures())
        {
            if (builtin.name == name) return &builtin;
        }
        return nullptr;
    }
}
