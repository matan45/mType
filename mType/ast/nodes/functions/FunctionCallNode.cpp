#include "FunctionCallNode.hpp"
#include <cstddef>
#include "../classes/MethodCallNode.hpp"
#include "../expressions/VariableNode.hpp"

namespace ast::nodes::functions
{
    FunctionCallNode::FunctionCallNode(const std::string& funcName, std::vector<std::unique_ptr<ASTNode>> args,
                                       const std::vector<std::string>& genericArgs,
                                       const SourceLocation& loc)
        : ASTNode(loc), functionName(funcName), arguments(std::move(args)), genericTypeArguments(genericArgs)
    {
    }

    // Backward compatibility constructor
    FunctionCallNode::FunctionCallNode(const std::string& funcName, std::vector<std::unique_ptr<ASTNode>> args,
                                       const SourceLocation& loc)
        : ASTNode(loc), functionName(funcName), arguments(std::move(args)), genericTypeArguments()
    {
    }

    FunctionCallNode::~FunctionCallNode() = default;

    const std::string& FunctionCallNode::getFunctionName() const
    {
        return functionName;
    }

    const std::vector<std::unique_ptr<ASTNode>>& FunctionCallNode::getArguments() const
    {
        return callOnThis ? callOnThis->getArguments() : arguments;
    }

    const std::vector<std::string>& FunctionCallNode::getGenericTypeArguments() const
    {
        return genericTypeArguments;
    }

    bool FunctionCallNode::hasGenericTypeArguments() const
    {
        return !genericTypeArguments.empty();
    }

    void FunctionCallNode::setFunctionName(const std::string& funcName)
    {
        functionName = funcName;
    }

    void FunctionCallNode::setArguments(std::vector<std::unique_ptr<ASTNode>> args)
    {
        callOnThis.reset();
        arguments = std::move(args);
    }

    void FunctionCallNode::setGenericTypeArguments(const std::vector<std::string>& genericArgs)
    {
        genericTypeArguments = genericArgs;
    }

    const std::string& FunctionCallNode::getImportedName() const
    {
        return importedName.empty() ? functionName : importedName;
    }

    void FunctionCallNode::setImportedName(const std::string& name)
    {
        importedName = name == functionName ? std::string() : name;
    }

    void FunctionCallNode::addArgument(std::unique_ptr<ASTNode> arg)
    {
        if (callOnThis)
        {
            callOnThis->addArgument(std::move(arg));
            return;
        }
        arguments.push_back(std::move(arg));
    }

    ast::nodes::classes::MethodCallNode& FunctionCallNode::asCallOnThis()
    {
        if (!callOnThis)
        {
            callOnThis = std::make_unique<ast::nodes::classes::MethodCallNode>(
                std::make_unique<ast::nodes::expressions::VariableNode>("this", location),
                functionName, std::move(arguments), false, genericTypeArguments, location);
        }
        return *callOnThis;
    }

    size_t FunctionCallNode::getArgumentCount() const
    {
        return getArguments().size();
    }

    Value FunctionCallNode::accept(ASTVisitor<Value>& visitor)
    {
        return visitor.visitFunctionCallNode(this);
    }

    std::unique_ptr<ASTNode> FunctionCallNode::clone() const
    {
        std::vector<std::unique_ptr<ASTNode>> clonedArgs;
        clonedArgs.reserve(getArgumentCount());
        for (const auto& arg : getArguments()) {
            if (arg) {
                clonedArgs.push_back(arg->clone());
            }
        }
        auto copy = std::make_unique<FunctionCallNode>(
            functionName,
            std::move(clonedArgs),
            genericTypeArguments,
            location
        );
        copy->importedName = importedName;
        return copy;
    }
}
