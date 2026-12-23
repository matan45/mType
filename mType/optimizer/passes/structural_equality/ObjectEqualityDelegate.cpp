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
                                                  const Parameters& parameters)
        {
            std::vector<std::unique_ptr<ASTNode>> arguments;
            arguments.push_back(std::make_unique<VariableNode>("this"));
            for (const auto& parameter : parameters)
            {
                arguments.push_back(std::make_unique<VariableNode>(parameter.first));
            }
            std::vector<std::unique_ptr<ASTNode>> statements;
            statements.push_back(std::make_unique<nodes::functions::ReturnNode>(
                std::make_unique<nodes::functions::FunctionCallNode>(native, std::move(arguments))));
            auto body = std::make_shared<nodes::statements::BlockNode>(std::move(statements));

            auto method = std::make_unique<MethodNode>(
                name, std::make_shared<GenericType>(result), parameters, std::static_pointer_cast<ASTNode>(body),
                /*isStatic*/ false, std::vector<GenericTypeParameter>{}, AccessModifier::PUBLIC, /*async*/ false);
            method->setSynthetic(true);
            return method;
        }
    }

    std::unique_ptr<MethodNode> ObjectEqualityDelegate::buildHashCodeMethod()
    {
        return buildDelegate("hashCode", value::ValueType::INT, constants::call::DEFAULT_HASH_CODE_NATIVE, {});
    }

    std::unique_ptr<MethodNode> ObjectEqualityDelegate::buildEqualsMethod()
    {
        // The parameter matches Object.equals exactly, see StructuralEqualityCodegen.
        return buildDelegate("equals", value::ValueType::BOOL, constants::call::DEFAULT_EQUALS_NATIVE,
                             {{"other", std::make_shared<GenericType>(std::string{"Object"})}});
    }
}
