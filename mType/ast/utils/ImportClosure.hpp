#pragma once

// The files a program consists of: the root and every file it imports, directly
// or not. An imported file hangs off ImportNode::getImportedAST(), set by the
// import resolver before the optimizer runs, and one AST is shared by all
// imports of the file. Every pass that goes into imported files uses this walk,
// because it enters each file once: following every import costs twice as much
// for each layer of files that import the same two files. It is a loop, not a
// recursion: a chain of a thousand imports would take a megabyte of native stack.
//
// Header-only, so the language server (which lists the pass sources it
// compiles) needs no extra wiring. It never sets an imported AST, so there the
// closure is the document.

#include "../nodes/statements/BlockNode.hpp"
#include "../nodes/statements/ImportNode.hpp"
#include "../nodes/statements/ProgramNode.hpp"

#include <cstddef>
#include <unordered_set>
#include <utility>
#include <vector>

namespace ast::utils
{
    namespace import_closure_detail
    {
        // The statements at program level and in blocks, the places where
        // imports sit.
        inline void appendStatements(ASTNode* node, std::vector<ASTNode*>& statements)
        {
            if (!node) return;
            if (auto* program = dynamic_cast<nodes::statements::ProgramNode*>(node))
            {
                for (const auto& statement : program->getStatements()) appendStatements(statement.get(), statements);
            }
            else if (auto* block = dynamic_cast<nodes::statements::BlockNode*>(node))
            {
                for (const auto& statement : block->getStatements()) appendStatements(statement.get(), statements);
            }
            else
            {
                statements.push_back(node);
            }
        }

        template <typename OnStatement, typename OnFileEnd>
        class Walk
        {
        public:
            // Skips the files in `entered` and adds those it enters.
            Walk(std::unordered_set<const ASTNode*>& entered, OnStatement onStatement, OnFileEnd onFileEnd)
                : entered(entered), onStatement(std::move(onStatement)), onFileEnd(std::move(onFileEnd))
            {
            }

            void run(ASTNode* root)
            {
                enterFile(root);
                while (!open.empty())
                {
                    OpenFile& file = open.back();
                    if (file.next == file.statements.size())
                    {
                        ASTNode* ended = file.ast;
                        open.pop_back();
                        onFileEnd(ended);
                        continue;
                    }
                    ASTNode* statement = file.statements[file.next++];
                    // A library import has no AST (LibraryLinker loads it).
                    if (auto* import = dynamic_cast<nodes::statements::ImportNode*>(statement))
                    {
                        enterFile(import->getImportedAST());
                    }
                    else
                    {
                        onStatement(statement);
                    }
                }
            }

        private:
            struct OpenFile
            {
                ASTNode* ast;
                std::vector<ASTNode*> statements;
                size_t next = 0;
            };

            void enterFile(ASTNode* file)
            {
                if (!file || !entered.insert(file).second) return;
                open.push_back({file, {}});
                appendStatements(file, open.back().statements);
            }

            std::vector<OpenFile> open;  // each imported by the one before
            std::unordered_set<const ASTNode*>& entered;
            OnStatement onStatement;
            OnFileEnd onFileEnd;
        };
    }

    /// The imports written in `file`, in order.
    inline std::vector<nodes::statements::ImportNode*> importsIn(ASTNode* file)
    {
        std::vector<ASTNode*> statements;
        import_closure_detail::appendStatements(file, statements);
        std::vector<nodes::statements::ImportNode*> imports;
        for (ASTNode* statement : statements)
        {
            if (auto* import = dynamic_cast<nodes::statements::ImportNode*>(statement)) imports.push_back(import);
        }
        return imports;
    }

    /// Calls `visit` for every top-level statement of `root` and of the files it
    /// imports, imports themselves excepted. An imported file's statements come
    /// where it is first imported.
    template <typename Visit>
    void forEachStatementInClosure(ASTNode* root, Visit visit)
    {
        std::unordered_set<const ASTNode*> entered;
        import_closure_detail::Walk walk(entered, std::move(visit), [](ASTNode*) {});
        walk.run(root);
    }

    /// Every program reachable from `root`, dependencies before their importers
    /// and `root` last. Leaves out the files in `entered` and adds the rest to it.
    inline std::vector<nodes::statements::ProgramNode*> collectProgramClosure(
        nodes::statements::ProgramNode* root, std::unordered_set<const ASTNode*>& entered)
    {
        std::vector<nodes::statements::ProgramNode*> programs;
        import_closure_detail::Walk walk(entered, [](ASTNode*) {}, [&programs](ASTNode* file) {
            if (auto* program = dynamic_cast<nodes::statements::ProgramNode*>(file)) programs.push_back(program);
        });
        walk.run(root);
        return programs;
    }

    inline std::vector<nodes::statements::ProgramNode*> collectProgramClosure(nodes::statements::ProgramNode* root)
    {
        std::unordered_set<const ASTNode*> entered;
        return collectProgramClosure(root, entered);
    }
}
