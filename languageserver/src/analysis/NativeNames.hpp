#pragma once

#include <string>

namespace mtype::lsp::analysis
{
    // MYT-756 — whether the language itself has a type or a function of that
    // name: no file declares it.
    bool isNativeType(const std::string& name);
    bool isNativeFunction(const std::string& name);
}
