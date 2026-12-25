#pragma once
#include "../../ASTNode.hpp"
#include <cstddef>
#include <string>
#include <vector>
#include <memory>

namespace ast::nodes::classes
{
    class MethodCallNode;

    class SuperMethodCallNode : public ASTNode
    {
    private:
        std::string methodName;
        std::vector<std::unique_ptr<ASTNode>> arguments;
        std::vector<std::string> genericTypeArguments; // `super.m<Int>(...)`
        std::unique_ptr<MethodCallNode> callOnSuper; // see asCallOnSuper()

    public:
        explicit SuperMethodCallNode(
            const std::string& method,
            std::vector<std::unique_ptr<ASTNode>> args,
            const SourceLocation& loc = SourceLocation(),
            std::vector<std::string> typeArgs = {});

        ~SuperMethodCallNode() override;

        const std::string& getMethodName() const;
        void setMethodName(const std::string& method);

        const std::vector<std::unique_ptr<ASTNode>>& getArguments() const;
        size_t getArgumentCount() const;
        const std::vector<std::string>& getGenericTypeArguments() const { return genericTypeArguments; }

        // This call as a method call on the variable `super`, whose type is the
        // parent class, for type inference. Built once and owned by this node;
        // it holds the arguments from then on, and getArguments() reads them
        // there, as FunctionCallNode::asCallOnThis() does.
        MethodCallNode& asCallOnSuper();

        Value accept(ASTVisitor<Value>& visitor) override;
        std::unique_ptr<ASTNode> clone() const override;
    };

    // The method call `node` is, `super.m()` included; null for anything else.
    MethodCallNode* methodCallOf(ASTNode* node);
}
