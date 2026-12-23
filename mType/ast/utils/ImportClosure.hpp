#pragma once

// The files a program consists of: the root and every file it imports, directly
// or not. An imported file hangs off ImportNode::getImportedAST(), set by the
// import resolver before the optimizer runs, and one AST is shared by all
// imports of the file. Every pass that goes into imported files uses this walk,
// because it enters each file once: following every import costs twice as much
// for each layer of files that import the same two files.
//
// Header-only, so the language server (which lists the pass sources it
// compiles) needs no extra wiring. It never sets an imported AST, so there the
// closure is the document.

#include "../nodes/statements/BlockNode.hpp"
#include "../nodes/statements/ImportNode.hpp"
#include "../nodes/statements/ProgramNode.hpp"

#include <unordered_set>
#include <utility>
#include <vector>

namespace ast::utils
{
    namespace import_closure_detail
    {
        // Imports sit at program level or in blocks, the places the import
        // resolver looks. A library import has no AST (LibraryLinker loads it).
        template <typename OnStatement, typename OnFileEnd>
        class Walk
        {
        public:
            Walk(OnStatement onStatement, OnFileEnd onFileEnd)
                : onStatement(std::move(onStatement)), onFileEnd(std::move(onFileEnd))
            {
            }

            void enterFile(ASTNode* file)
            {
                if (!file || !entered.insert(file).second) return;
                visit(file);
                onFileEnd(file);
            }

        private:
            void visit(ASTNode* node)
            {
                if (!node) return;
                if (auto* program = dynamic_cast<nodes::statements::ProgramNode*>(node))
                {
                    for (const auto& statement : program->getStatements()) visit(statement.get());
                }
                else if (auto* block = dynamic_cast<nodes::statements::BlockNode*>(node))
                {
                    for (const auto& statement : block->getStatements()) visit(statement.get());
                }
                else if (auto* import = dynamic_cast<nodes::statements::ImportNode*>(node))
                {
                    enterFile(import->getImportedAST());
                }
                else
                {
                    onStatement(node);
                }
            }

            OnStatement onStatement;
            OnFileEnd onFileEnd;
            std::unordered_set<const ASTNode*> entered;
        };
    }

    /// Calls `visit` for every top-level statement of `root` and of the files it
    /// imports, imports themselves excepted. An imported file's statements come
    /// where it is first imported.
    template <typename Visit>
    void forEachStatementInClosure(ASTNode* root, Visit visit)
    {
        import_closure_detail::Walk walk(std::move(visit), [](ASTNode*) {});
        walk.enterFile(root);
    }

    /// Every program reachable from `root`, dependencies before their importers
    /// and `root` last.
    inline std::vector<nodes::statements::ProgramNode*> collectProgramClosure(nodes::statements::ProgramNode* root)
    {
        std::vector<nodes::statements::ProgramNode*> programs;
        import_closure_detail::Walk walk([](ASTNode*) {}, [&programs](ASTNode* file) {
            if (auto* program = dynamic_cast<nodes::statements::ProgramNode*>(file)) programs.push_back(program);
        });
        walk.enterFile(root);
        return programs;
    }
}
