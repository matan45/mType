#pragma once
#include <string>
#include <vector>

namespace ast { class ASTNode; }

namespace vm::compiler::types
{
    /**
     * MYT-749: what the body of a `for` has made sure of when the update runs.
     * The update is compiled above the body, so what is known at the end of the
     * body is not there yet: `for (Node? n = h; ; n = n.next) { if (n == null)
     * { break; } ... }`. Counts the guards among the statements of the body
     * that every way to the update goes through.
     */
    class LoopGuardFacts
    {
    public:
        static std::vector<std::string> nonNullAtUpdate(ast::ASTNode* body);
    };
}
