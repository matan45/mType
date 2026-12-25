#include "TypeUseBoundsPass.hpp"
#include <algorithm>
#include <utility>
#include "../../../ast/utils/AstChildren.hpp"
#include "../../../ast/GenericType.hpp"
#include "../../../ast/GenericTypeParameter.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/ConstructorNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/classes/InterfaceNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/classes/SuperConstructorCallNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../ast/nodes/expressions/ArrayCreationNode.hpp"
#include "../../../ast/nodes/expressions/CastExpression.hpp"
#include "../../../ast/nodes/expressions/InstanceOfExpression.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../ast/nodes/functions/FunctionNode.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../ast/nodes/statements/CatchNode.hpp"
#include "../../../ast/nodes/statements/ForEachNode.hpp"
#include "../../../ast/nodes/statements/MatchCaseNode.hpp"
#include "../../../ast/nodes/statements/ProgramNode.hpp"
#include "../../../ast/utils/ImportClosure.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::validation
{
    namespace classes = ast::nodes::classes;
    namespace expressions = ast::nodes::expressions;
    namespace functions = ast::nodes::functions;
    namespace statements = ast::nodes::statements;

    TypeUseBoundsPass::TypeUseBoundsPass(const environment::Environment& environment, Report report,
                                         ReportUnknown reportUnknown)
        : checker(environment), report(std::move(report)), reportUnknown(std::move(reportUnknown))
    {
    }

    void TypeUseBoundsPass::requireBounds(const environment::Environment& environment, ast::ASTNode* root)
    {
        TypeUseBoundsPass pass(environment, [](const types::TypeArgumentViolation& violation,
                                               const ast::SourceLocation& location) {
            throw errors::TypeException(violation.message, location);
        }, [](const std::string& name, const ast::SourceLocation& location) {
            throw errors::TypeException("Undefined type '" + name + "'. Did you forget to import it?", location);
        });
        for (auto* program : ast::utils::collectProgramClosure(dynamic_cast<statements::ProgramNode*>(root)))
        {
            pass.run(program);
        }
    }

    void TypeUseBoundsPass::run(ast::ASTNode* root)
    {
        scope.clear();
        replaced.clear();
        enclosingClass = nullptr;
        unboundParameters.clear();
        visit(root);
    }

    void TypeUseBoundsPass::visit(ast::ASTNode* node)
    {
        if (!node)
        {
            return;
        }
        const size_t enclosing = replaced.size();
        checkOwnTypes(node);
        ast::utils::AstChildren::forEach(node, [this](ast::ASTNode* child) { visit(child); });
        leaveParameters(enclosing);
        leaveDeclaration(node);
    }

    void TypeUseBoundsPass::enterStaticMember(const std::string& member)
    {
        if (!enclosingClass)
        {
            return;
        }
        staticMember = member;
        for (const auto& parameter : enclosingClass->getGenericParameters())
        {
            unboundParameters.push_back(parameter.name);
        }
    }

    void TypeUseBoundsPass::leaveDeclaration(const ast::ASTNode* node)
    {
        if (node == enclosingClass)
        {
            enclosingClass = nullptr;
        }
        else if (!unboundParameters.empty() && (dynamic_cast<const classes::MethodNode*>(node) ||
                                                dynamic_cast<const classes::FieldNode*>(node)))
        {
            unboundParameters.clear();
        }
    }

    void TypeUseBoundsPass::leaveParameters(size_t enclosing)
    {
        for (; replaced.size() > enclosing; replaced.pop_back())
        {
            auto& [name, outer] = replaced.back();
            if (outer)
            {
                scope[name] = std::move(*outer);
            }
            else
            {
                scope.erase(name);
            }
        }
    }

    void TypeUseBoundsPass::checkOwnTypes(ast::ASTNode* node)
    {
        if (!checkTypeDeclaration(node) && !checkMember(node) && !checkStatement(node))
        {
            checkExpression(node);
        }
    }

    bool TypeUseBoundsPass::checkTypeDeclaration(ast::ASTNode* node)
    {
        if (auto* declared = dynamic_cast<classes::ClassNode*>(node))
        {
            enclosingClass = declared;
            enterParameters(declared->getGenericParameters(), node->getLocation());
            checkParents({declared->getParentClassName()}, node->getLocation());
            checkParents(declared->getImplementedInterfaces(), node->getLocation());
            return true;
        }
        if (auto* declared = dynamic_cast<classes::InterfaceNode*>(node))
        {
            enterParameters(declared->getGenericParameters(), node->getLocation());
            checkParents(declared->getExtendedInterfaces(), node->getLocation());
            // AstChildren lists no children for an interface: it has no bodies.
            for (const auto& method : declared->getMethods())
            {
                visit(method.get());
            }
            return true;
        }
        return false;
    }

    template <typename Callable>
    void TypeUseBoundsPass::checkSignature(const Callable& callable)
    {
        enterParameters(callable.getGenericTypeParameters(), callable.getLocation());
        for (const auto& [name, type] : callable.getGenericParameters())
        {
            check(type.get(), callable.getLocation());
        }
        check(callable.getGenericReturnType().get(), callable.getLocation());
    }

    bool TypeUseBoundsPass::checkMember(ast::ASTNode* node)
    {
        if (auto* field = dynamic_cast<classes::FieldNode*>(node))
        {
            if (field->getIsStatic())
            {
                enterStaticMember("Static field '" + field->getName() + "'");
            }
            check(field->getGenericType().get(), node->getLocation());
            return true;
        }
        if (auto* method = dynamic_cast<classes::MethodNode*>(node))
        {
            if (method->getIsStatic())
            {
                enterStaticMember("Static method '" + method->getName() + "'");
            }
            checkSignature(*method);
            return true;
        }
        if (auto* function = dynamic_cast<functions::FunctionNode*>(node))
        {
            checkSignature(*function);
            return true;
        }
        if (auto* constructor = dynamic_cast<classes::ConstructorNode*>(node))
        {
            for (const auto& [name, type] : constructor->getParametersWithTypes())
            {
                check(::types::TypeConversionUtils::getTypeDisplayName(type), node->getLocation());
            }
            visit(constructor->getSuperInitializer());
            return true;
        }
        return false;
    }

    bool TypeUseBoundsPass::checkStatement(ast::ASTNode* node)
    {
        if (auto* assignment = dynamic_cast<statements::AssignmentNode*>(node))
        {
            check(assignment->getClassName(), node->getLocation());
            return true;
        }
        if (auto* handler = dynamic_cast<statements::CatchNode*>(node))
        {
            check(handler->getExceptionType(), node->getLocation());
            return true;
        }
        if (auto* loop = dynamic_cast<statements::ForEachNode*>(node))
        {
            check(loop->getVariableTypeInfo().className, node->getLocation());
            return true;
        }
        if (auto* matched = dynamic_cast<statements::MatchCaseNode*>(node))
        {
            check(matched->getTypeName(), node->getLocation());
            return true;
        }
        return false;
    }

    bool TypeUseBoundsPass::checkExpression(ast::ASTNode* node)
    {
        if (auto* created = dynamic_cast<classes::NewNode*>(node))
        {
            check(created->getClassName(), node->getLocation());
        }
        else if (auto* array = dynamic_cast<expressions::ArrayCreationNode*>(node))
        {
            check(array->getElementTypeInfo().className, node->getLocation());
        }
        else if (auto* cast = dynamic_cast<expressions::CastExpression*>(node))
        {
            check(cast->getTargetType(), node->getLocation());
        }
        else if (auto* test = dynamic_cast<expressions::InstanceOfExpression*>(node))
        {
            check(test->getTargetType()->toString(), node->getLocation());
        }
        else if (auto* lambda = dynamic_cast<expressions::LambdaNode*>(node))
        {
            for (const auto& parameter : lambda->getParameters())
            {
                check(parameter.type.get(), node->getLocation());
            }
        }
        else if (auto* call = dynamic_cast<functions::FunctionCallNode*>(node))
        {
            checkAll(call->getGenericTypeArguments(), node->getLocation());
        }
        else if (auto* methodCall = dynamic_cast<classes::MethodCallNode*>(node))
        {
            checkAll(methodCall->getGenericTypeArguments(), node->getLocation());
        }
        else if (auto* superCall = dynamic_cast<classes::SuperMethodCallNode*>(node))
        {
            checkAll(superCall->getGenericTypeArguments(), node->getLocation());
        }
        else
        {
            return false;
        }
        return true;
    }

    void TypeUseBoundsPass::enterParameters(const std::vector<ast::GenericTypeParameter>& parameters,
                                            const ast::SourceLocation& location)
    {
        for (const auto& parameter : parameters)
        {
            const auto outer = scope.find(parameter.name);
            replaced.emplace_back(parameter.name,
                                  outer == scope.end() ? std::nullopt : std::make_optional(outer->second));
            scope[parameter.name] = parameter.constraints;
            std::erase(unboundParameters, parameter.name);
        }
        for (const auto& parameter : parameters)
        {
            for (const auto& bound : parameter.constraints)
            {
                check(bound, location);
            }
        }
    }

    void TypeUseBoundsPass::requireKnownNames(const std::string& type, const ast::SourceLocation& location)
    {
        if (!reportUnknown)
        {
            return;
        }
        if (const auto name = checker.unknownName(type, scope))
        {
            reportUnknown(*name, location);
        }
    }

    void TypeUseBoundsPass::check(const std::string& type, const ast::SourceLocation& location)
    {
        requireKnownNames(type, location);
        checkBoundInStaticMember(type, location);
        // Most types take no arguments.
        if (type.find('<') == std::string::npos)
        {
            return;
        }
        if (const auto violation = checker.check(type, scope))
        {
            report(*violation, location);
        }
    }

    void TypeUseBoundsPass::checkBoundInStaticMember(const std::string& type, const ast::SourceLocation& location)
    {
        if (unboundParameters.empty())
        {
            return;
        }
        for (const auto& name : ::types::TypeConversionUtils::typeIdentifiers(type))
        {
            if (std::find(unboundParameters.begin(), unboundParameters.end(), name) != unboundParameters.end())
            {
                report({staticMember + " cannot use the type parameter '" + name + "' of its class '" +
                        enclosingClass->getClassName() + "'"}, location);
                return;
            }
        }
    }

    void TypeUseBoundsPass::check(const ast::GenericType* type, const ast::SourceLocation& location)
    {
        if (type)
        {
            check(type->toString(), location);
        }
    }

    void TypeUseBoundsPass::checkParents(const std::vector<std::string>& types, const ast::SourceLocation& location)
    {
        for (const auto& type : types)
        {
            requireKnownNames(type, location);
            if (const auto violation = checker.checkParent(type, scope))
            {
                report(*violation, location);
            }
        }
    }

    void TypeUseBoundsPass::checkAll(const std::vector<std::string>& types, const ast::SourceLocation& location)
    {
        for (const auto& type : types)
        {
            check(type, location);
        }
    }
}
