#include "DeclaredTypes.hpp"

#include "TypeNames.hpp"

#include "../../../mType/ast/ASTNode.hpp"
#include "../../../mType/ast/GenericType.hpp"
#include "../../../mType/ast/nodes/classes/ConstructorNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodNode.hpp"
#include "../../../mType/ast/nodes/expressions/BoolNode.hpp"
#include "../../../mType/ast/nodes/expressions/FloatNode.hpp"
#include "../../../mType/ast/nodes/expressions/IntegerNode.hpp"
#include "../../../mType/ast/nodes/expressions/StringNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionNode.hpp"
#include "../../../mType/ast/nodes/statements/AssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/ForEachNode.hpp"

namespace mtype::lsp::analysis
{
    namespace
    {
        // A primitive keeps its ValueType; a class, generic or array spelling
        // goes through the LSP's single spelling parser.
        ::types::UnifiedTypePtr fromValueTypeOrName(value::ValueType type, const std::string& className)
        {
            return className.empty() ? ::types::UnifiedType::primitive(type)
                                     : unifiedTypeFromTypeName(className);
        }

        using ParameterList = std::vector<std::pair<std::string, ::types::UnifiedTypePtr>>;

        ParameterList fromGenericParameters(
            const std::vector<std::pair<std::string, std::shared_ptr<ast::GenericType>>>& params)
        {
            ParameterList result;
            result.reserve(params.size());
            for (const auto& [name, type] : params) {
                result.emplace_back(name, unifiedTypeOf(type.get()));
            }
            return result;
        }
    }

    ::types::UnifiedTypePtr declaredTypeOf(const ast::nodes::statements::AssignmentNode& node)
    {
        if (node.getVariableType() == value::ValueType::VOID) return nullptr;
        return fromValueTypeOrName(node.getVariableType(), node.getClassName());
    }

    ::types::UnifiedTypePtr declaredTypeOf(const ast::nodes::statements::ForEachNode& node)
    {
        const auto& info = node.getVariableTypeInfo();
        return fromValueTypeOrName(info.baseType, info.className);
    }

    ParameterList callableParameters(const ast::ASTNode& callable)
    {
        if (auto* f = dynamic_cast<const ast::nodes::functions::FunctionNode*>(&callable)) {
            return fromGenericParameters(f->getGenericParameters());
        }
        if (auto* m = dynamic_cast<const ast::nodes::classes::MethodNode*>(&callable)) {
            return fromGenericParameters(m->getGenericParameters());
        }
        // Constructor parameters are ParameterTypes that already carry the
        // full spelling (ParameterParser: forClass("Box<Int>") / forArray("Foo[]")).
        ParameterList result;
        if (auto* c = dynamic_cast<const ast::nodes::classes::ConstructorNode*>(&callable)) {
            for (const auto& [name, type] : c->getParametersWithTypes()) {
                result.emplace_back(name, unifiedTypeFromTypeName(type.toString()));
            }
        }
        return result;
    }

    ::types::UnifiedTypePtr literalTypeOf(const ast::ASTNode* node)
    {
        if (dynamic_cast<const ast::nodes::expressions::IntegerNode*>(node)) {
            return ::types::UnifiedType::primitive(value::ValueType::INT);
        }
        if (dynamic_cast<const ast::nodes::expressions::FloatNode*>(node)) {
            return ::types::UnifiedType::primitive(value::ValueType::FLOAT);
        }
        if (dynamic_cast<const ast::nodes::expressions::StringNode*>(node)) {
            return ::types::UnifiedType::primitive(value::ValueType::STRING);
        }
        if (dynamic_cast<const ast::nodes::expressions::BoolNode*>(node)) {
            return ::types::UnifiedType::primitive(value::ValueType::BOOL);
        }
        return nullptr;
    }
}
