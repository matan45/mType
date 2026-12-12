#pragma once

#include <array>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mtype::lsp::analysis
{
    // MYT-429 — signatures of the native builtins signature help knows. They
    // are registered as native functions (BuiltinNatives.cpp), not as typed
    // FunctionDefinitions, so the registry can't describe them. A user
    // function of the same name wins over these. InlayHintHandler keeps its
    // own parameter-name list for the same names.
    struct BuiltinSignature
    {
        std::string_view name;
        std::vector<std::pair<std::string, std::string>> params;  // (type, name)
        std::string_view returnType;
    };

    inline const std::vector<BuiltinSignature>& builtinSignatures()
    {
        static const std::vector<BuiltinSignature> table = {
            {"print", {{"any", "value"}}, "void"},
            {"hashCode", {{"any", "object"}}, "int"},
            {"strLength", {{"string", "string"}}, "int"},
            {"parsePrimitive", {{"any", "value"}}, "string"},
        };
        return table;
    }

    inline const BuiltinSignature* findBuiltinSignature(std::string_view name)
    {
        for (const auto& builtin : builtinSignatures()) {
            if (builtin.name == name) return &builtin;
        }
        return nullptr;
    }
}
