#pragma once

// MYT-561: the AST builders ProxyCodegen needs beyond the Lombok ones it
// reuses (this, variables, field access and assignment, string literals,
// return, blocks). Each builds the node the parser builds for the same source.

#include "../lombok/LombokAstBuilders.hpp"
#include "../../../ast/GenericType.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../ast/nodes/expressions/CastExpression.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace optimizer::passes::proxy::detail
{
    using namespace lombok::detail;
    using ast::GenericType;
    using errors::SourceLocation;
    using Nodes = std::vector<std::unique_ptr<ast::ASTNode>>;

    inline std::unique_ptr<ast::ASTNode> makeInt(int64_t value)
    {
        return std::make_unique<ast::nodes::expressions::IntegerNode>(value);
    }

    // `[e0, e1, ...]`
    inline std::unique_ptr<ast::ASTNode> makeArray(Nodes elements, const SourceLocation& loc = SourceLocation())
    {
        auto literal = std::make_unique<ast::nodes::expressions::ArrayLiteralNode>(std::move(elements), loc);
        literal->setTakesPrimitives(true);
        return literal;
    }

    // `receiver.method(args)`
    inline std::unique_ptr<ast::ASTNode> makeCall(std::unique_ptr<ast::ASTNode> receiver, const std::string& method,
                                                  Nodes args, const SourceLocation& loc)
    {
        return std::make_unique<ast::nodes::classes::MethodCallNode>(
            std::move(receiver), method, std::move(args), /*isStatic*/ false, std::vector<std::string>{}, loc);
    }

    // `Owner::method(args)` (the parser makes a non-generic one a function call)
    inline std::unique_ptr<ast::ASTNode> makeStaticCall(const std::string& owner, const std::string& method,
                                                        Nodes args, const SourceLocation& loc = SourceLocation())
    {
        return std::make_unique<ast::nodes::functions::FunctionCallNode>(owner + "::" + method, std::move(args), loc);
    }

    // `collection[index]`
    inline std::unique_ptr<ast::ASTNode> makeIndex(std::unique_ptr<ast::ASTNode> collection,
                                                   std::unique_ptr<ast::ASTNode> index, const SourceLocation& loc)
    {
        return std::make_unique<ast::nodes::expressions::IndexAccessNode>(std::move(collection), std::move(index), loc);
    }

    // `(type) expr`
    inline std::unique_ptr<ast::ASTNode> makeCast(std::unique_ptr<ast::ASTNode> expr, std::shared_ptr<GenericType> type,
                                                  const SourceLocation& loc)
    {
        return std::make_unique<ast::nodes::expressions::CastExpression>(std::move(expr), std::move(type), loc);
    }

    inline std::shared_ptr<GenericType> cloneType(const GenericType& type)
    {
        return std::make_shared<GenericType>(type);
    }

    // `Element[]`, as the type parser builds it.
    inline std::shared_ptr<GenericType> arrayOf(const std::string& elementName)
    {
        std::vector<std::shared_ptr<GenericType>> element{ std::make_shared<GenericType>(elementName) };
        return std::make_shared<GenericType>("Array", element);
    }
}
