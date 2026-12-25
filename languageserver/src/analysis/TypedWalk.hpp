#pragma once

#include "AstPositionIndex.hpp"
#include "OperandTypes.hpp"
#include "ScopeResolver.hpp"
#include "TypeHierarchy.hpp"
#include "../../../mType/diagnostics/Diagnostic.hpp"
#include "../../../mType/diagnostics/ExceptionConverter.hpp"
#include "../../../mType/errors/TypeException.hpp"

#include <memory>
#include <utility>
#include <vector>

namespace mtype::lsp { struct Document; }

namespace mtype::lsp::analysis
{
    // MYT-756 — a walk over the nodes of a document, the children before their
    // parent, which knows the names and the types at each. For the analyzers
    // that report what the compiler says about an expression.
    class TypedWalk
    {
    public:
        TypedWalk(const TypedWalk&) = delete;
        TypedWalk& operator=(const TypedWalk&) = delete;
        virtual ~TypedWalk() = default;

        std::vector<diagnostics::Diagnostic> run();

    protected:
        // Borrowed; it has an environment.
        explicit TypedWalk(const Document& doc);

        // Called for each node when its children were judged: what is made of a
        // wrong operand is not reported again.
        virtual void judge(const ast::ASTNode* node) = 0;

        const Document& document() const { return doc_; }
        const TypeHierarchy& hierarchy() const { return hierarchy_; }

        // A root -> the node being judged.
        const std::vector<const ast::ASTNode*>& path() const { return path_; }

        // Of the node being judged; the next one changes what is in them.
        const CompletionScope& scopeHere() { return scopes_.at(path_); }
        OperandTypes& typesHere();

        // Reports the TypeException that `rule` throws. The type of
        // `expression` is not known from then on.
        template <typename Rule>
        void check(const ast::ASTNode* expression, const Rule& rule)
        {
            try {
                rule();
            } catch (const errors::TypeException& error) {
                typesHere().forget(expression);
                found_.push_back(diagnostics::fromException(error));
            }
        }

    private:
        void visit(const ast::ASTNode* node);

        const Document& doc_;
        const TypeHierarchy hierarchy_;
        OperandTypes::Names importedNames_;
        std::vector<const ast::ASTNode*> path_;
        ScopeResolver scopes_;
        std::unique_ptr<OperandTypes> types_;  // of the class and callable below
        const ast::ASTNode* class_ = nullptr;
        const ast::ASTNode* callable_ = nullptr;
        std::vector<diagnostics::Diagnostic> found_;
    };
}
