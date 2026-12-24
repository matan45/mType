#include "StatementCompiler.hpp"
#include <cstddef>
#include "../../../errors/TypeException.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"

namespace vm::compiler::visitors
{
    void StatementCompiler::validateLambdaAssignment(ast::AssignmentNode* node, bool /*isReassignment*/,
                                                     const std::string& /*existingClassName*/)
    {
        auto* value = node->getValue();
        if (!value || !dynamic_cast<ast::LambdaNode*>(value))
        {
            return;
        }

        auto* lambdaNode = dynamic_cast<ast::LambdaNode*>(value);
        value::ValueType varType = node->getVariableType();

        // Lambda reassignment checking is disabled because we cannot distinguish
        // between first assignment after declaration and lambda-to-lambda
        // reassignment at compile time without runtime value information.

        if (varType == value::ValueType::OBJECT && !node->getClassName().empty())
        {
            auto interfaceDef = ctx.env->findInterface(node->getClassName());
            if (interfaceDef && !interfaceDef->isFunctionalInterface())
            {
                auto methodSignatures = interfaceDef->getMethodSignatures();
                throw errors::TypeException(
                    "Cannot assign lambda to non-functional interface '" + node->getClassName() + "'. " +
                    "Lambdas can only be assigned to interfaces with exactly one method. " +
                    "Interface '" + node->getClassName() + "' has " + std::to_string(methodSignatures.size()) +
                    " methods. " +
                    "Consider using a functional interface (single method) or implement the interface explicitly.",
                    node->getLocation()
                );
            }

            if (interfaceDef && interfaceDef->isFunctionalInterface())
            {
                if (const auto* functionalMethod = interfaceDef->getFunctionalMethod())
                {
                    const auto& methodSig = *functionalMethod;

                    size_t lambdaParamCount = lambdaNode->getParameters().size();
                    size_t interfaceParamCount = methodSig.parameters.size();
                    if (lambdaParamCount != interfaceParamCount)
                    {
                        throw errors::TypeException(
                            "Lambda parameter count mismatch for interface '" + node->getClassName() + "'. " +
                            "Lambda has " + std::to_string(lambdaParamCount) + " parameter(s) but " +
                            "interface method '" + methodSig.name + "' expects " + std::to_string(interfaceParamCount) + " parameter(s).",
                            node->getLocation()
                        );
                    }
                }
            }
        }
    }
}
