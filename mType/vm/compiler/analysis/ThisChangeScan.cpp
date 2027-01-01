#include "ThisChangeScan.hpp"

#include <algorithm>
#include "ValuePath.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/expressions/AwaitExpression.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../ast/nodes/functions/FunctionNode.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../ast/nodes/statements/DoWhileNode.hpp"
#include "../../../ast/nodes/statements/ForEachNode.hpp"
#include "../../../ast/nodes/statements/ForNode.hpp"
#include "../../../ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../ast/nodes/statements/WhileNode.hpp"
#include "../../../ast/utils/AstChildren.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/FieldDefinition.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../../token/TokenType.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::analysis
{
    namespace
    {
        using runtimeTypes::klass::ClassDefinition;
        using runtimeTypes::klass::MethodDefinition;

        const std::string THIS = "this";

        // Code of its own, with another `this` or none.
        bool isDeclaration(ast::ASTNode* node)
        {
            return dynamic_cast<ast::FunctionNode*>(node) || dynamic_cast<ast::ClassNode*>(node);
        }

        // An `await` that is not a lambda's.
        bool waits(ast::ASTNode* node)
        {
            if (!node || isDeclaration(node) || dynamic_cast<ast::LambdaNode*>(node))
            {
                return false;
            }
            bool found = dynamic_cast<ast::nodes::expressions::AwaitExpression*>(node) != nullptr;
            ast::utils::AstChildren::forEach(node, [&](ast::ASTNode* child) { found = found || waits(child); });
            return found;
        }

        // The parameters without `this`, which the compiler registers as the first one.
        std::vector<std::string> parameterNames(const MethodDefinition& method)
        {
            std::vector<std::string> names;
            for (const auto& parameter : method.getParameters())
            {
                if (parameter.first != THIS)
                {
                    names.push_back(parameter.first);
                }
            }
            return names;
        }
    }

    ThisChangeScan::ThisChangeScan(const ClassDefinition& owner, const environment::Environment& environment)
        : owner(owner), environment(environment), names(std::vector<std::string>{})
    {
    }

    std::vector<ThisChangeScan::Change> ThisChangeScan::run(ast::ASTNode* body,
                                                            const std::vector<std::string>& parameters)
    {
        names = LocalNameScopes(parameters);
        changes.clear();
        wait = Wait::None;
        scan(body);
        return changes;
    }

    void ThisChangeScan::scan(ast::ASTNode* node)
    {
        if (!node || isDeclaration(node))
        {
            return;
        }
        names.enter(node);
        if (auto* lambda = dynamic_cast<ast::LambdaNode*>(node))
        {
            scanLambda(*lambda);
        }
        else if (!scanLoopNode(node))
        {
            scanChildren(node);
        }
        note(node);
        names.leave(node);
    }

    void ThisChangeScan::scanChildren(ast::ASTNode* node)
    {
        ast::utils::AstChildren::forEach(node, [this](ast::ASTNode* child) { scan(child); });
    }

    // What an async lambda waits for does not hold up the code after it.
    void ThisChangeScan::scanLambda(const ast::LambdaNode& lambda)
    {
        const Wait waitOutside = wait;
        const bool wasInLambda = inLambda;
        inLambda = true;
        scan(lambda.getBody());
        inLambda = wasInLambda;
        wait = waitOutside;
    }

    bool ThisChangeScan::scanLoopNode(ast::ASTNode* node)
    {
        if (auto* loop = dynamic_cast<ast::WhileNode*>(node))
        {
            scanLoop(nullptr, {loop->getCondition(), loop->getBody()});
        }
        else if (auto* loop = dynamic_cast<ast::DoWhileNode*>(node))
        {
            scanLoop(nullptr, {loop->getBody(), loop->getCondition()});
        }
        else if (auto* loop = dynamic_cast<ast::ForNode*>(node))
        {
            scanLoop(loop->getInitialization(), {loop->getCondition(), loop->getBody(), loop->getUpdate()});
        }
        else if (auto* loop = dynamic_cast<ast::ForEachNode*>(node))
        {
            scanLoop(loop->getCollection(), {loop->getBody()});
        }
        else
        {
            return false;
        }
        return true;
    }

    void ThisChangeScan::scanLoop(ast::ASTNode* once, const std::vector<ast::ASTNode*>& repeated)
    {
        scan(once);
        if (wait == Wait::None && std::any_of(repeated.begin(), repeated.end(), waits))
        {
            wait = Wait::InLoop;
        }
        for (ast::ASTNode* part : repeated)
        {
            scan(part);
        }
    }

    void ThisChangeScan::note(ast::ASTNode* node)
    {
        if (dynamic_cast<ast::nodes::expressions::AwaitExpression*>(node))
        {
            wait = Wait::Before;
        }
        else if (auto* store = dynamic_cast<ast::MemberAssignmentNode*>(node))
        {
            noteStore(store->getObject(), store->getMemberName(), *node);
        }
        else if (auto* assignment = dynamic_cast<ast::AssignmentNode*>(node))
        {
            if (!LocalNameScopes::declaresLocal(*assignment))
            {
                noteStore(nullptr, assignment->getVariableName(), *node);
            }
        }
        else if (auto* unary = dynamic_cast<ast::nodes::expressions::UnaryExpNode*>(node))
        {
            if (unary->getOperator() != token::TokenType::INCREMENT &&
                unary->getOperator() != token::TokenType::DECREMENT)
            {
                return;
            }
            if (auto* member = dynamic_cast<ast::MemberAccessNode*>(unary->getOperand()))
            {
                noteStore(member->getObject(), member->getMemberName(), *node);
            }
            else if (auto* variable = dynamic_cast<ast::VariableNode*>(unary->getOperand()))
            {
                noteStore(nullptr, variable->getName(), *node);
            }
        }
        else if (auto* call = dynamic_cast<ast::MethodCallNode*>(node))
        {
            noteCall(call->getObject(), call->getMethodName(), call->getArgumentCount(), *node);
        }
        else if (auto* bare = dynamic_cast<ast::FunctionCallNode*>(node))
        {
            if (!names.isLocal(bare->getFunctionName()))
            {
                noteCall(nullptr, bare->getFunctionName(), bare->getArgumentCount(), *node);
            }
        }
    }

    // `object` is null for a bare name.
    void ThisChangeScan::noteStore(ast::ASTNode* object, const std::string& member, const ast::ASTNode& site)
    {
        if (!object)
        {
            if (isField(member))
            {
                add(member, false, site);
            }
            return;
        }
        const Place place = placeOf(object);
        if (place.type && place.type->getInstanceFields().count(member) > 0)
        {
            add(place.field.empty() ? member : place.field, false, site);
        }
    }

    void ThisChangeScan::noteCall(ast::ASTNode* object, const std::string& method, size_t arguments,
                                  const ast::ASTNode& site)
    {
        const ClassDefinition* type = object ? placeOf(object).type : &owner;
        if (type && changesThis(*type, method, arguments))
        {
            add(method, true, site);
        }
    }

    void ThisChangeScan::add(const std::string& name, bool isCall, const ast::ASTNode& site)
    {
        changes.push_back({name, isCall, wait, inLambda, site.getLocation()});
    }

    bool ThisChangeScan::isField(const std::string& name) const
    {
        return owner.getInstanceFields().count(name) > 0 && !names.isLocal(name);
    }

    ThisChangeScan::Place ThisChangeScan::placeOf(ast::ASTNode* object) const
    {
        ValuePath path = ValuePath::of(object);
        if (path.root != THIS)
        {
            if (!isField(path.root))
            {
                return {};
            }
            path.fields.insert(path.fields.begin(), path.root);
        }
        const ClassDefinition* type = &owner;
        for (const auto& field : path.fields)
        {
            const auto declared = type->getInstanceFields().find(field);
            if (declared == type->getInstanceFields().end() || !declared->second->getUnifiedType())
            {
                return {};
            }
            const std::string name =
                ::types::TypeConversionUtils::stripNullable(declared->second->getUnifiedType()->toString());
            type = environment.findClass(name.substr(0, name.find('<'))).get();
            if (!type || !type->isValueClass())
            {
                return {};
            }
        }
        return {type, path.fields.empty() ? "" : path.fields.front()};
    }

    // Every overload that takes that many arguments: which one is called is
    // decided later.
    bool ThisChangeScan::changesThis(const ClassDefinition& type, const std::string& method, size_t arguments) const
    {
        const auto declared = type.getInstanceMethods().find(method);
        if (declared == type.getInstanceMethods().end())
        {
            return false;
        }
        bool found = false;
        for (const auto& overload : declared->second)
        {
            if (!overload || parameterNames(*overload).size() != arguments)
            {
                continue;
            }
            VisitedMethods own;
            if (!changesThis(type, *overload, outerVisited ? *outerVisited : own))
            {
                return false;
            }
            found = true;
        }
        return found;
    }

    bool ThisChangeScan::changesThis(const ClassDefinition& type, const MethodDefinition& method,
                                     VisitedMethods& visited) const
    {
        if (!method.getBody())
        {
            return method.mutatesThis();  // of a compiled library
        }
        if (!visited.insert(&method).second)
        {
            return false;  // recursion: decided where it started
        }
        ThisChangeScan scanOfMethod(type, environment);
        scanOfMethod.outerVisited = &visited;
        const auto found = scanOfMethod.run(method.getBody(), parameterNames(method));
        return std::any_of(found.begin(), found.end(), [](const Change& change) { return !change.inLambda; });
    }
}
