#pragma once

#include "../../../mType/errors/SourceLocation.hpp"

#include <string>
#include <vector>

namespace ast::nodes::statements { class ProgramNode; }

namespace mtype::lsp::analysis
{
    // A function a file declares. Two of one name and one signature are one
    // function declared twice (the compiler's FunctionRegistrar).
    struct DeclaredFunction
    {
        std::string name;
        std::string signature;  // the types of its parameters
        errors::SourceLocation place;
    };

    // From a parse that kept import aliases as written.
    std::vector<DeclaredFunction> declaredFunctions(const ast::nodes::statements::ProgramNode& program);
}
