#pragma once

// MYT-652: the programs a synthesis pass works on, the root and every module it
// imports (directly or not). An imported module hangs off
// ImportNode::getImportedAST(), set by the import resolver before the optimizer
// runs; the compiler later compiles those same cached ASTs. A pass that walked
// only the root's statements left every imported class without its synthesized
// members (no Lombok getters or builder, no structural equals/hashCode), and a
// project or .mtcLib build, whose root only imports its files, got none at all.
//
// Header-only `inline`, like ClassShapePolicy.hpp, so the language server
// (which lists the pass sources it compiles) needs no extra wiring. The
// language server never sets an imported AST, so its closure is the document.

#include "../../../ast/nodes/statements/BlockNode.hpp"
#include "../../../ast/nodes/statements/ImportNode.hpp"
#include "../../../ast/nodes/statements/ProgramNode.hpp"

#include <memory>
#include <unordered_set>
#include <vector>

namespace optimizer::passes::shared
{
    namespace import_closure_detail
    {
        using ast::nodes::statements::BlockNode;
        using ast::nodes::statements::ImportNode;
        using ast::nodes::statements::ProgramNode;
        using Statements = std::vector<std::unique_ptr<ast::ASTNode>>;

        inline void visitProgram(ProgramNode* program, std::vector<ProgramNode*>& out,
                                 std::unordered_set<const ast::ASTNode*>& seen);

        // Imports sit at program level or in blocks, the places the import
        // resolver looks. A library import has no AST (LibraryLinker loads it).
        inline void visitStatements(const Statements& statements, std::vector<ProgramNode*>& out,
                                    std::unordered_set<const ast::ASTNode*>& seen)
        {
            for (const auto& statement : statements)
            {
                if (auto* import = dynamic_cast<ImportNode*>(statement.get()))
                {
                    if (!import->isLibraryImport())
                    {
                        visitProgram(dynamic_cast<ProgramNode*>(import->getImportedAST()), out, seen);
                    }
                }
                else if (auto* block = dynamic_cast<BlockNode*>(statement.get()))
                {
                    visitStatements(block->getStatements(), out, seen);
                }
            }
        }

        inline void visitProgram(ProgramNode* program, std::vector<ProgramNode*>& out,
                                 std::unordered_set<const ast::ASTNode*>& seen)
        {
            if (!program || !seen.insert(program).second)
            {
                return;  // unresolved, or already listed (diamond, repeated import)
            }
            visitStatements(program->getStatements(), out, seen);
            out.push_back(program);  // after its dependencies
        }
    }

    // Every program reachable from `root` through resolved imports, each once,
    // dependencies before their importers and `root` last.
    inline std::vector<ast::nodes::statements::ProgramNode*> collectProgramClosure(
        ast::nodes::statements::ProgramNode* root)
    {
        std::vector<ast::nodes::statements::ProgramNode*> out;
        std::unordered_set<const ast::ASTNode*> seen;
        import_closure_detail::visitProgram(root, out, seen);
        return out;
    }
}
