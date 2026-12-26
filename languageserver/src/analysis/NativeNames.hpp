#pragma once

#include <string>

namespace mtype::lsp::analysis
{
    // MYT-756 — whether the language itself has a type or a function of that
    // name: no file declares it.
    bool isNativeType(const std::string& name);
    bool isNativeFunction(const std::string& name);

    // Also those that the compiler and the runtime know by their name while
    // the standard library declares them: `5` as an object is an `Int`.
    bool isLanguageType(const std::string& name);

    // Whether every object has a method of that name.
    bool isObjectMethod(const std::string& name);

    // Whether the engine calls a method of that name on an object of a
    // @Script class.
    bool isScriptHook(const std::string& name);
}
