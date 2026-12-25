#include "ComputingMembers.hpp"

#include <algorithm>
#include <unordered_map>
#include "../../../ast/utils/AstChildren.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../ast/nodes/expressions/FloatNode.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../ast/nodes/expressions/StringNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/functions/ReturnNode.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../ast/nodes/statements/BlockNode.hpp"
#include "../../../ast/nodes/statements/IfNode.hpp"
#include "../../../ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/ConstructorDefinition.hpp"
#include "../../../environment/registry/FieldDefinition.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../../token/TokenType.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::analysis
{
    namespace
    {
        using ::types::TypeConversionUtils;
        using runtimeTypes::klass::ClassDefinition;
        using value::ValueType;

        // What the scan has to know of a variable: a `+` with a number in it
        // calls no toString().
        enum class Holds
        {
            Number,
            OwnClass,  // an object of the class itself
            Other
        };

        bool isNumberType(ValueType type)
        {
            return type == ValueType::INT || type == ValueType::FLOAT;
        }

        class BodyScan
        {
        public:
            BodyScan(const ClassDefinition& owner, const environment::Environment& environment, bool fillsObject)
                : owner(owner), environment(environment), fillsObject(fillsObject)
            {
            }

            // False when the name is taken by a variable of another kind.
            bool declare(const std::string& name, ValueType type, const std::string& typeName)
            {
                const bool ownClass = TypeConversionUtils::extractBaseTypeName(
                                          TypeConversionUtils::stripNullable(typeName)) == owner.getName();
                const Holds holds = isNumberType(type) ? Holds::Number : ownClass ? Holds::OwnClass : Holds::Other;
                return variables.emplace(name, holds).first->second == holds;
            }

            bool onlyComputes(ast::ASTNode* node)
            {
                if (!node)
                {
                    return true;
                }
                bool computes = isAllowed(node);
                const bool known = ast::utils::AstChildren::forEach(node, [&](ast::ASTNode* child) {
                    computes = computes && onlyComputes(child);
                });
                return computes && known;
            }

        private:
            const ClassDefinition& owner;
            const environment::Environment& environment;
            const bool fillsObject;  // a constructor or a field initializer: may store to fields of `this`
            std::unordered_map<std::string, Holds> variables;

            // The node itself, without its children.
            bool isAllowed(ast::ASTNode* node)
            {
                if (auto* assignment = dynamic_cast<ast::AssignmentNode*>(node)) return storesVariable(*assignment);
                if (auto* store = dynamic_cast<ast::MemberAssignmentNode*>(node))
                {
                    return fillsObject && isThis(store->getObject());
                }
                if (auto* created = dynamic_cast<ast::NewNode*>(node)) return onlyFills(*created);
                if (auto* operation = dynamic_cast<ast::BinaryOpNode*>(node))
                {
                    return operation->getOperator() != token::TokenType::PLUS || isNumber(operation->getLeft()) ||
                           isNumber(operation->getRight());
                }
                if (auto* unary = dynamic_cast<ast::UnaryOpNode*>(node))
                {
                    return unary->getOperator() != token::TokenType::INCREMENT &&
                           unary->getOperator() != token::TokenType::DECREMENT;
                }
                return dynamic_cast<ast::BlockNode*>(node) || dynamic_cast<ast::ReturnNode*>(node) ||
                       dynamic_cast<ast::IfNode*>(node) || dynamic_cast<ast::TernaryOpNode*>(node) ||
                       dynamic_cast<ast::VariableNode*>(node) || dynamic_cast<ast::MemberAccessNode*>(node) ||
                       dynamic_cast<ast::IntegerNode*>(node) || dynamic_cast<ast::FloatNode*>(node) ||
                       dynamic_cast<ast::StringNode*>(node) || dynamic_cast<ast::BoolNode*>(node) ||
                       dynamic_cast<ast::NullNode*>(node);
            }

            bool storesVariable(const ast::AssignmentNode& assignment)
            {
                const std::string& name = assignment.getVariableName();
                if (assignment.getVariableType() != ValueType::VOID)
                {
                    // Not over a field: its name means the field again after
                    // the block.
                    return !assignment.getIsStatic() && owner.getInstanceFields().count(name) == 0 &&
                           declare(name, assignment.getVariableType(), assignment.getClassName());
                }
                return variables.count(name) > 0 || (fillsObject && owner.getInstanceFields().count(name) > 0);
            }

            bool onlyFills(const ast::NewNode& created) const
            {
                const std::string name = TypeConversionUtils::extractBaseTypeName(created.getClassName());
                if (name == owner.getName())
                {
                    return ComputingMembers::constructorsOnlyFill(owner);
                }
                const auto other = environment.findClass(name);
                return other && ComputingMembers::constructorsOnlyFill(*other);
            }

            static bool isThis(ast::ASTNode* node)
            {
                auto* variable = dynamic_cast<ast::VariableNode*>(node);
                return variable && variable->getName() == "this";
            }

            bool isNumberField(const std::string& name) const
            {
                const auto& fields = owner.getInstanceFields();
                const auto field = fields.find(name);
                return field != fields.end() && field->second && isNumberType(field->second->getType());
            }

            // Certainly a number: `false` says nothing.
            bool isNumber(ast::ASTNode* node) const
            {
                if (auto* operation = dynamic_cast<ast::BinaryOpNode*>(node))
                {
                    return isNumber(operation->getLeft()) && isNumber(operation->getRight());
                }
                if (auto* unary = dynamic_cast<ast::UnaryOpNode*>(node)) return isNumber(unary->getOperand());
                if (auto* variable = dynamic_cast<ast::VariableNode*>(node))
                {
                    const auto known = variables.find(variable->getName());
                    return known == variables.end() ? isNumberField(variable->getName())
                                                    : known->second == Holds::Number;
                }
                if (auto* member = dynamic_cast<ast::MemberAccessNode*>(node))
                {
                    auto* object = dynamic_cast<ast::VariableNode*>(member->getObject());
                    const auto known = object ? variables.find(object->getName()) : variables.end();
                    const bool ofOwnClass = isThis(object) ||
                                            (known != variables.end() && known->second == Holds::OwnClass);
                    return ofOwnClass && isNumberField(member->getMemberName());
                }
                return dynamic_cast<ast::IntegerNode*>(node) || dynamic_cast<ast::FloatNode*>(node);
            }
        };

        bool initializersOnlyCompute(const ast::ClassNode& classNode, const ClassDefinition& classDef,
                                     const environment::Environment& environment)
        {
            const auto& fields = classNode.getFields();
            return std::all_of(fields.begin(), fields.end(), [&](const auto& member) {
                auto* field = dynamic_cast<ast::FieldNode*>(member.get());
                return field && (field->getIsStatic() ||
                                 BodyScan(classDef, environment, true).onlyComputes(field->getInitialValue()));
            });
        }
    }

    void ComputingMembers::mark(const ast::ClassNode& classNode, ClassDefinition& classDef,
                                const environment::Environment& environment)
    {
        if (initializersOnlyCompute(classNode, classDef, environment))
        {
            for (const auto& constructor : classDef.getConstructors())
            {
                BodyScan scan(classDef, environment, true);
                for (const auto& [name, type] : constructor->getParametersWithTypes())
                {
                    scan.declare(name, type.basicType, type.className.value_or(""));
                }
                constructor->setOnlyFillsObject(scan.onlyComputes(constructor->getBody()));
            }
        }
        for (const auto& [name, overloads] : classDef.getInstanceMethods())
        {
            for (const auto& method : overloads)
            {
                BodyScan scan(classDef, environment, false);
                for (const auto& [parameter, type] : method->getUnifiedParameters())
                {
                    const std::string typeName = type ? type->toString() : "";
                    const bool number = typeName == "int" || typeName == "float";
                    scan.declare(parameter, number ? ValueType::FLOAT : ValueType::OBJECT, typeName);
                }
                method->setOnlyComputes(method->getBody() && !method->getIsAsync() &&
                                        scan.onlyComputes(method->getBody()));
            }
        }
    }

    bool ComputingMembers::constructorsOnlyFill(const ClassDefinition& valueClass)
    {
        const auto& constructors = valueClass.getConstructors();
        return valueClass.isValueClass() && !constructors.empty() &&
               std::all_of(constructors.begin(), constructors.end(),
                           [](const auto& constructor) { return constructor->onlyFillsObject(); });
    }

    bool ComputingMembers::methodsOnlyCompute(const ClassDefinition& valueClass, const std::string& name)
    {
        const auto& methods = valueClass.getInstanceMethods();
        const auto overloads = methods.find(name);
        return valueClass.isValueClass() && overloads != methods.end() &&
               std::all_of(overloads->second.begin(), overloads->second.end(),
                           [](const auto& method) { return method->onlyComputes(); });
    }
}
