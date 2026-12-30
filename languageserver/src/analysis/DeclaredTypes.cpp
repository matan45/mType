#include "DeclaredTypes.hpp"

#include "TypeNames.hpp"

#include "../../../mType/ast/ASTNode.hpp"
#include "../../../mType/ast/GenericType.hpp"
#include "../../../mType/ast/GenericTypeParameter.hpp"
#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/ConstructorNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodNode.hpp"
#include "../../../mType/ast/nodes/expressions/BoolNode.hpp"
#include "../../../mType/ast/nodes/expressions/FloatNode.hpp"
#include "../../../mType/ast/nodes/expressions/IntegerNode.hpp"
#include "../../../mType/ast/nodes/expressions/StringNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionNode.hpp"
#include "../../../mType/ast/nodes/statements/AssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/ForEachNode.hpp"
#include "../../../mType/vm/compiler/types/TypeValidator.hpp"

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

        // `getGenericTypeParameters`, not `getGenericParameters`: on functions
        // and methods the latter are the VALUE parameters.
        const std::vector<ast::GenericTypeParameter>* typeParametersOf(const ast::ASTNode* callable)
        {
            if (auto* f = dynamic_cast<const ast::nodes::functions::FunctionNode*>(callable)) {
                return &f->getGenericTypeParameters();
            }
            if (auto* m = dynamic_cast<const ast::nodes::classes::MethodNode*>(callable)) {
                return &m->getGenericTypeParameters();
            }
            return nullptr;
        }

        std::optional<std::vector<std::string>> boundsIn(const std::vector<ast::GenericTypeParameter>& params,
                                                         const std::string& name)
        {
            for (const auto& param : params) {
                if (param.name == name) return param.constraints;
            }
            return std::nullopt;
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

    std::optional<std::vector<std::string>> typeParameterBounds(const std::string& name,
                                                                const ast::ASTNode* callable,
                                                                const ast::nodes::classes::ClassNode* cls)
    {
        if (const auto* params = typeParametersOf(callable)) {
            if (auto bounds = boundsIn(*params, name)) return bounds;
        }
        if (cls) return boundsIn(cls->getGenericParameters(), name);
        return std::nullopt;
    }

    void useTypeParameters(vm::compiler::types::TypeValidator& validator, const ast::ASTNode* callable,
                           const ast::nodes::classes::ClassNode* cls)
    {
        const auto boundsOf = [callable, cls](const std::string& name) {
            return typeParameterBounds(name, callable, cls);
        };
        validator.setTypeParameterOracle([boundsOf](const std::string& name) { return boundsOf(name).has_value(); });
        validator.setTypeParameterBounds([boundsOf](const std::string& name) {
            return boundsOf(name).value_or(std::vector<std::string>{});
        });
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
