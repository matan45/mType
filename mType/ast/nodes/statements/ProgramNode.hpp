#pragma once
#include "../../ASTNode.hpp"
#include <cstddef>
#include <vector>
#include <memory>
#include <optional>

namespace ast::nodes::statements
{
    class ProgramNode : public ASTNode
    {
    private:
        std::vector<std::unique_ptr<ASTNode>> statements;
        std::optional<SourceLocation> firstGetClassCall;

    public:
        explicit ProgramNode(const SourceLocation& loc = SourceLocation());

        explicit ProgramNode(std::vector<std::unique_ptr<ASTNode>> stmts, const SourceLocation& loc = SourceLocation());

        const std::vector<std::unique_ptr<ASTNode>>& getStatements() const;
        
        void addStatement(std::unique_ptr<ASTNode> statement);

        void setStatements(std::vector<std::unique_ptr<ASTNode>> stmts);

        /// Puts `statement` before every other one.
        void prependStatement(std::unique_ptr<ASTNode> statement);

        size_t getStatementCount() const;

        /// MYT-718: the file's first built-in `x.getClass()` call, recorded by
        /// the parser: the program then needs lib/reflect's Class.
        const std::optional<SourceLocation>& getFirstGetClassCall() const;
        void setFirstGetClassCall(std::optional<SourceLocation> location);

        Value accept(ASTVisitor<Value>& visitor) override;

        std::unique_ptr<ASTNode> clone() const override;
    };
}
