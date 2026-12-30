#include "SuperMethodCallNode.hpp"
#include <cstddef>
#include "MethodCallNode.hpp"
#include "../expressions/VariableNode.hpp"

namespace ast::nodes::classes
{
    SuperMethodCallNode::SuperMethodCallNode(
        const std::string& method,
        std::vector<std::unique_ptr<ASTNode>> args,
        const SourceLocation& loc,
        std::vector<std::string> typeArgs)
        : ASTNode(loc), methodName(method), arguments(std::move(args)), genericTypeArguments(std::move(typeArgs))
    {
    }

    SuperMethodCallNode::~SuperMethodCallNode() = default;

    const std::string& SuperMethodCallNode::getMethodName() const
    {
        return methodName;
    }

    void SuperMethodCallNode::setMethodName(const std::string& method)
    {
        methodName = method;
        if (callOnSuper)
        {
            callOnSuper->setMethodName(method);
        }
    }

    const std::vector<std::unique_ptr<ASTNode>>& SuperMethodCallNode::getArguments() const
    {
        return callOnSuper ? callOnSuper->getArguments() : arguments;
    }

    size_t SuperMethodCallNode::getArgumentCount() const
    {
        return getArguments().size();
    }

    MethodCallNode& SuperMethodCallNode::asCallOnSuper()
    {
        if (!callOnSuper)
        {
            callOnSuper = std::make_unique<MethodCallNode>(
                std::make_unique<expressions::VariableNode>("super", location), methodName, std::move(arguments),
                false, genericTypeArguments, location);
        }
        return *callOnSuper;
    }

    MethodCallNode* methodCallOf(ASTNode* node)
    {
        if (auto* superCall = dynamic_cast<SuperMethodCallNode*>(node))
        {
            return &superCall->asCallOnSuper();
        }
        return dynamic_cast<MethodCallNode*>(node);
    }

    Value SuperMethodCallNode::accept(ASTVisitor<Value>& visitor)
    {
        return visitor.visitSuperMethodCallNode(this);
    }

    std::unique_ptr<ASTNode> SuperMethodCallNode::clone() const
    {
        std::vector<std::unique_ptr<ASTNode>> clonedArgs;
        clonedArgs.reserve(getArgumentCount());
        for (const auto& arg : getArguments()) {
            if (arg) {
                clonedArgs.push_back(arg->clone());
            }
        }
        return std::make_unique<SuperMethodCallNode>(methodName, std::move(clonedArgs), location,
                                                     genericTypeArguments);
    }
}
