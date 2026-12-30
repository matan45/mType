#include "ObjectEqualityDelegate.hpp"
#include <string>
#include <utility>
#include <vector>

#include "../../../ast/GenericType.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../ast/nodes/functions/ReturnNode.hpp"
#include "../../../ast/nodes/statements/BlockNode.hpp"
#include "../../../constants/CallConstants.hpp"
#include "../../../value/ValueType.hpp"

namespace optimizer::passes::structural_equality
{
    using namespace ast;
    using Parameters = std::vector<std::pair<std::string, std::shared_ptr<GenericType>>>;

    namespace
    {
        // public `name`(parameters): result { return native(this, parameters); }
        std::unique_ptr<MethodNode> buildDelegate(const char* name, value::ValueType result, const char* native,
                                                  const Parameters& parameters, const SourceLocation& at)
        {
            std::vector<std::unique_ptr<ASTNode>> arguments;
            arguments.push_back(std::make_unique<VariableNode>("this", at));
            for (const auto& parameter : parameters)
            {
                arguments.push_back(std::make_unique<VariableNode>(parameter.first, at));
            }
            std::vector<std::unique_ptr<ASTNode>> statements;
            statements.push_back(std::make_unique<nodes::functions::ReturnNode>(
                std::make_unique<nodes::functions::FunctionCallNode>(native, std::move(arguments), at), at));
            auto body = std::make_shared<nodes::statements::BlockNode>(std::move(statements), at);

            auto method = std::make_unique<MethodNode>(
                name, std::make_shared<GenericType>(result), parameters, std::static_pointer_cast<ASTNode>(body),
                /*isStatic*/ false, std::vector<GenericTypeParameter>{}, AccessModifier::PUBLIC, /*async*/ false, at);
            method->setSynthetic(true);
            return method;
        }
    }

    std::unique_ptr<MethodNode> ObjectEqualityDelegate::buildHashCodeMethod(const SourceLocation& at)
    {
        return buildDelegate("hashCode", value::ValueType::INT, constants::call::DEFAULT_HASH_CODE_NATIVE, {}, at);
    }

    std::unique_ptr<MethodNode> ObjectEqualityDelegate::buildEqualsMethod(const SourceLocation& at)
    {
        // The parameter matches Object.equals exactly, see StructuralEqualityCodegen.
        return buildDelegate("equals", value::ValueType::BOOL, constants::call::DEFAULT_EQUALS_NATIVE,
                             {{"other", std::make_shared<GenericType>(std::string{"Object"})}}, at);
    }
}
