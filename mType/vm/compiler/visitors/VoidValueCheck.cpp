#include "VoidValueCheck.hpp"
#include <string>
#include "CompilerContext.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../ast/nodes/expressions/AwaitExpression.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../errors/TypeException.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        std::string callText(ast::ASTNode* call)
        {
            if (auto* function = dynamic_cast<ast::FunctionCallNode*>(call))
            {
                return function->getFunctionName() + "()";
            }
            if (auto* method = ast::nodes::classes::methodCallOf(call))
            {
                return method->getMethodName() + "()";
            }
            if (auto* awaited = dynamic_cast<ast::nodes::expressions::AwaitExpression*>(call))
            {
                return "await " + callText(awaited->getExpressionPtr());
            }
            return "the call";
        }
    }

    void VoidValueCheck::requireValue(CompilerContext& ctx, ast::ASTNode* value)
    {
        if (!value)
        {
            return;
        }
        if (auto* call = voidCallIn(ctx, value))
        {
            throw errors::TypeException(
                "Cannot use the result of '" + callText(call) + "' as a value: it returns void",
                call->getLocation());
        }
    }

    void VoidValueCheck::requireArguments(CompilerContext& ctx,
                                          const std::vector<std::unique_ptr<ast::ASTNode>>& arguments)
    {
        for (const auto& argument : arguments)
        {
            requireValue(ctx, argument.get());
        }
    }

    void VoidValueCheck::requireStatement(CompilerContext& ctx, ast::ASTNode* call)
    {
        if (call != ctx.currentStatement)
        {
            requireValue(ctx, call);
        }
    }

    VoidValueCheck::StatementCall::StatementCall(CompilerContext& ctx, ast::ASTNode* node)
        : ctx(ctx), enclosing(ctx.currentStatement)
    {
        if (voidCallIn(ctx, node))
        {
            ctx.currentStatement = node;
        }
    }

    VoidValueCheck::StatementCall::~StatementCall()
    {
        ctx.currentStatement = enclosing;
    }

    ast::ASTNode* VoidValueCheck::voidCallIn(CompilerContext& ctx, ast::ASTNode* value)
    {
        if (auto* conditional = dynamic_cast<ast::TernaryOpNode*>(value))
        {
            if (auto* call = voidCallIn(ctx, conditional->getTrueExpression()))
            {
                return call;
            }
            return voidCallIn(ctx, conditional->getFalseExpression());
        }
        return ctx.typeInference.isVoidCall(value) ? value : nullptr;
    }
}
