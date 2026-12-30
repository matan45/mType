#pragma once
#include <string>
#include <vector>

namespace ast { class ASTNode; }

namespace vm::compiler::analysis
{
    // `p.a.b`: the variable a member path starts at ("" for anything else) and
    // the fields it goes through, outermost first.
    struct ValuePath
    {
        std::string root;
        std::vector<std::string> fields;

        static ValuePath of(ast::ASTNode* object);
    };
}
