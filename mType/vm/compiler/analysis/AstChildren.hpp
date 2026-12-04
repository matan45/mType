#pragma once

#include <functional>

namespace ast { class ASTNode; }

namespace vm::compiler::analysis
{
    /**
     * MYT-611: the child nodes of an AST node, in source order. The one table
     * that knows every node kind, for analyses that walk a whole body.
     *
     * Children are the nested statements and expressions. Declared types,
     * names, annotations and parameter lists are not children.
     */
    class AstChildren
    {
    public:
        using Visitor = std::function<void(ast::ASTNode*)>;

        // Calls `visit` for every non-null child of `node`. Returns false for
        // a node kind the table does not know: the caller must then assume
        // the worst about that subtree.
        static bool forEach(ast::ASTNode* node, const Visitor& visit);
    };
}
