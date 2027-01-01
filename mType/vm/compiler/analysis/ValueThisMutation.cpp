#include "ValueThisMutation.hpp"

#include <unordered_map>
#include "LocalNameScopes.hpp"
#include "../../../ast/utils/AstChildren.hpp"
#include "../../../ast/GenericType.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../ast/nodes/statements/MemberAssignmentNode.hpp"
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
        // What one class offers the scan: for each instance field the class
        // a call on it has to be judged by (empty when no call on the field
        // is ever written back: a primitive, an array, a type parameter),
        // and the names of the instance methods.
        struct ClassShape
        {
            std::unordered_map<std::string, std::string> fieldClass;
            std::unordered_set<std::string> methodNames;
        };

        // What one method body does to `this`.
        struct BodyFacts
        {
            bool assignsThis = false;
            std::unordered_set<std::string> callsOnThis;
        };

        // `Counter` for `Counter?` and for `Counter<int>`.
        std::string classNameOf(const std::string& typeName)
        {
            const std::string plain = ::types::TypeConversionUtils::stripNullable(typeName);
            return plain.substr(0, plain.find('<'));
        }

        bool isThis(ast::ASTNode* node)
        {
            auto* variable = dynamic_cast<ast::VariableNode*>(node);
            return variable && variable->getName() == "this";
        }

        std::vector<std::string> parametersOf(const ast::MethodNode& method)
        {
            std::vector<std::string> names;
            for (const auto& parameter : method.getGenericParameters())
            {
                names.push_back(parameter.first);
            }
            return names;
        }

        // One walk over a method body, in source order. A bare name is a
        // field of `this` unless it is a local there (LocalNameScopes).
        class BodyScan
        {
        public:
            BodyScan(const ClassShape& shape, const environment::Environment& environment,
                     const ast::MethodNode& method)
                : shape(shape), environment(environment), names(parametersOf(method))
            {
                scan(method.getBodyPtr());
            }

            BodyFacts facts;

        private:
            const ClassShape& shape;
            const environment::Environment& environment;
            LocalNameScopes names;

            bool isField(const std::string& name) const
            {
                return shape.fieldClass.count(name) > 0 && !names.isLocal(name);
            }

            // The field of `this` a member chain goes through first: "inner"
            // for `this.inner.x` and for `inner.x`. Empty when the chain does
            // not start at `this` or at a bare field name.
            std::string firstFieldOf(ast::ASTNode* node) const
            {
                std::string first;
                while (auto* member = dynamic_cast<ast::MemberAccessNode*>(node))
                {
                    first = member->getMemberName();
                    node = member->getObject();
                }
                if (isThis(node))
                {
                    return first;
                }
                auto* variable = dynamic_cast<ast::VariableNode*>(node);
                return variable && isField(variable->getName()) ? variable->getName() : "";
            }

            // `this`, or a chain rooted at `this` or at a bare field name.
            bool reachesThis(ast::ASTNode* node) const
            {
                return isThis(node) || !firstFieldOf(node).empty();
            }

            // A call on a field of `this` changes `this` when the field holds
            // a value object and the method changes that object: the changed
            // object is written back into the field.
            bool callChangesField(const std::string& field, const std::string& method) const
            {
                auto it = shape.fieldClass.find(field);
                if (it == shape.fieldClass.end() || it->second.empty())
                {
                    return false;
                }
                if (auto fieldClass = environment.findClass(it->second))
                {
                    // A reference class: the call changes the object the
                    // field refers to, not the field.
                    return fieldClass->isValueClass() && ValueThisMutation::hasMutatingMethod(*fieldClass, method);
                }
                // An interface is a reference; any other name is a class that
                // is not registered yet.
                return environment.findInterface(it->second) == nullptr;
            }

            void note(ast::ASTNode* node)
            {
                if (auto* store = dynamic_cast<ast::MemberAssignmentNode*>(node))
                {
                    facts.assignsThis = reachesThis(store->getObject());
                }
                else if (auto* assignment = dynamic_cast<ast::AssignmentNode*>(node))
                {
                    facts.assignsThis =
                        !LocalNameScopes::declaresLocal(*assignment) && isField(assignment->getVariableName());
                }
                else if (auto* unary = dynamic_cast<ast::nodes::expressions::UnaryExpNode*>(node))
                {
                    const bool steps = unary->getOperator() == token::TokenType::INCREMENT ||
                                       unary->getOperator() == token::TokenType::DECREMENT;
                    facts.assignsThis = steps && reachesThis(unary->getOperand()) && !isThis(unary->getOperand());
                }
                else if (auto* call = dynamic_cast<ast::MethodCallNode*>(node))
                {
                    if (isThis(call->getObject()))
                    {
                        facts.callsOnThis.insert(call->getMethodName());
                        return;
                    }
                    const std::string field = firstFieldOf(call->getObject());
                    facts.assignsThis = !field.empty() && callChangesField(field, call->getMethodName());
                }
                else if (auto* bare = dynamic_cast<ast::FunctionCallNode*>(node))
                {
                    if (shape.methodNames.count(bare->getFunctionName()) > 0)
                    {
                        facts.callsOnThis.insert(bare->getFunctionName());
                    }
                }
            }

            void scan(ast::ASTNode* node)
            {
                if (!node || facts.assignsThis)
                {
                    return;
                }
                names.enter(node);
                note(node);

                const bool known = ast::utils::AstChildren::forEach(node, [this](ast::ASTNode* child) { scan(child); });
                if (!known)
                {
                    facts.assignsThis = true;
                }
                names.leave(node);
            }
        };

        // The class a call on `field` is judged by (see ClassShape).
        std::string judgedClass(const ast::FieldNode& field, const std::unordered_set<std::string>& typeParameters)
        {
            const auto type = field.getGenericType();
            if (!type)
            {
                return field.getType() == value::ValueType::OBJECT ? "?" : "";  // "?" is no class: unknown
            }
            const std::string declared = classNameOf(type->getBaseTypeName());
            const bool holdsObject = field.getType() == value::ValueType::OBJECT &&
                                     !::types::TypeConversionUtils::hasArraySuffix(type->getBaseTypeName()) &&
                                     typeParameters.count(declared) == 0;
            return holdsObject ? declared : "";
        }

        ClassShape shapeOf(const ast::ClassNode& classNode)
        {
            std::unordered_set<std::string> typeParameters;
            for (const auto& parameter : classNode.getGenericParameters())
            {
                typeParameters.insert(parameter.name);
            }
            ClassShape shape;
            for (const auto& member : classNode.getFields())
            {
                auto* field = dynamic_cast<ast::FieldNode*>(member.get());
                if (field && !field->getIsStatic())
                {
                    shape.fieldClass[field->getName()] = judgedClass(*field, typeParameters);
                }
            }
            for (const auto& member : classNode.getMethods())
            {
                auto* method = dynamic_cast<ast::MethodNode*>(member.get());
                if (method && !method->getIsStatic())
                {
                    shape.methodNames.insert(method->getName());
                }
            }
            return shape;
        }
    }

    std::unordered_set<const ast::MethodNode*> ValueThisMutation::mutatingMethods(
        const ast::ClassNode& classNode, const environment::Environment& environment)
    {
        const ClassShape shape = shapeOf(classNode);
        std::vector<std::pair<const ast::MethodNode*, BodyFacts>> methods;
        for (const auto& member : classNode.getMethods())
        {
            auto* method = dynamic_cast<ast::MethodNode*>(member.get());
            if (!method || method->getIsStatic() || !method->getBodyPtr())
            {
                continue;
            }
            methods.emplace_back(method, BodyScan(shape, environment, *method).facts);
        }

        std::unordered_set<const ast::MethodNode*> mutating;
        std::unordered_set<std::string> mutatingNames;
        for (bool grew = true; grew;)
        {
            grew = false;
            for (const auto& [method, facts] : methods)
            {
                if (mutating.count(method) > 0)
                {
                    continue;
                }
                bool changes = facts.assignsThis;
                for (const auto& callee : facts.callsOnThis)
                {
                    changes = changes || mutatingNames.count(callee) > 0;
                }
                if (changes)
                {
                    mutating.insert(method);
                    mutatingNames.insert(method->getName());
                    grew = true;
                }
            }
        }
        return mutating;
    }

    bool ValueThisMutation::hasMutatingMethod(const runtimeTypes::klass::ClassDefinition& classDef,
                                              const std::string& method)
    {
        const auto& methods = classDef.getInstanceMethods();
        auto found = methods.find(method);
        if (found == methods.end())
        {
            return false;
        }
        for (const auto& overload : found->second)
        {
            if (overload && overload->mutatesThis())
            {
                return true;
            }
        }
        return false;
    }

    bool ValueThisMutation::callChangesVariable(const std::string& rootClass, const std::vector<std::string>& fields,
                                                const std::string& method,
                                                const environment::Environment& environment)
    {
        auto current = environment.findClass(classNameOf(rootClass));
        for (const auto& field : fields)
        {
            if (!current || !current->isValueClass())
            {
                return false;  // the path leaves the variable's value object
            }
            const auto& declared = current->getInstanceFields();
            auto found = declared.find(field);
            if (found == declared.end() || !found->second || !found->second->getUnifiedType())
            {
                return false;
            }
            current = environment.findClass(classNameOf(found->second->getUnifiedType()->toString()));
        }
        return current && current->isValueClass() && hasMutatingMethod(*current, method);
    }
}
