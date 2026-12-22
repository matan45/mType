#include "LombokPolicy.hpp"
#include "LombokAstBuilders.hpp"

#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/ConstructorNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../shared/ClassShapePolicy.hpp"
#include "../../../ast/GenericType.hpp"
#include "../../../types/TypeConversionUtils.hpp"

#include <cctype>
#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>

namespace optimizer::passes::lombok
{
    using ast::nodes::classes::ConstructorNode;
    using ast::nodes::classes::FieldNode;
    using ast::nodes::classes::MethodNode;

    bool LombokPolicy::isShapeSkippable(const ast::ClassNode* node)
    {
        return shared::isSkippableShape(node);
    }

    bool LombokPolicy::hasMethod(const ast::ClassNode* node, const std::string& name, size_t arity)
    {
        return shared::hasMethod(node, name, arity);
    }

    bool LombokPolicy::hasConstructorWithSignature(
        const ast::ClassNode* node,
        const std::vector<value::ParameterType>& paramTypes)
    {
        for (const auto& ctorAst : node->getConstructors())
        {
            auto* ctor = dynamic_cast<const ConstructorNode*>(ctorAst.get());
            if (!ctor) continue;
            const auto& params = ctor->getParametersWithTypes();
            if (params.size() != paramTypes.size()) continue;

            bool allMatch = true;
            for (size_t i = 0; i < params.size(); ++i)
            {
                if (!(params[i].second == paramTypes[i]))
                {
                    allMatch = false;
                    break;
                }
            }
            if (allMatch) return true;
        }
        return false;
    }

    bool LombokPolicy::hasNoArgConstructor(const ast::ClassNode* node)
    {
        for (const auto& ctorAst : node->getConstructors())
        {
            auto* ctor = dynamic_cast<const ConstructorNode*>(ctorAst.get());
            if (!ctor) continue;
            if (ctor->getParameterCount() == 0) return true;
        }
        return false;
    }

    std::vector<const ast::FieldNode*>
    LombokPolicy::collectOwnInstanceFields(const ast::ClassNode* node)
    {
        return shared::collectOwnInstanceFields(node);
    }

    namespace
    {
        // MYT-498: the type-parameter bindings of a class, as type text
        // ("T" -> "Engine").
        using Bindings = std::unordered_map<std::string, std::string>;

        std::string trimmed(const std::string& s)
        {
            const size_t start = s.find_first_not_of(" \t");
            if (start == std::string::npos) return "";
            return s.substr(start, s.find_last_not_of(" \t") - start + 1);
        }

        // "Base<Engine, List<Num>>" -> {"Engine", "List<Num>"}.
        std::vector<std::string> typeArgumentsOf(const std::string& spelled)
        {
            std::vector<std::string> args;
            const size_t open = spelled.find('<');
            const size_t close = spelled.rfind('>');
            if (open == std::string::npos || close == std::string::npos || close <= open) return args;
            int depth = 0;
            size_t start = open + 1;
            for (size_t i = open + 1; i < close; ++i)
            {
                if (spelled[i] == '<') ++depth;
                else if (spelled[i] == '>') --depth;
                else if (spelled[i] == ',' && depth == 0)
                {
                    args.push_back(trimmed(spelled.substr(start, i - start)));
                    start = i + 1;
                }
            }
            args.push_back(trimmed(spelled.substr(start, close - start)));
            return args;
        }

        bool isIdentifierChar(char c)
        {
            return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
        }

        // Replaces each whole identifier of `text` that `bindings` binds.
        std::string substituteText(const std::string& text, const Bindings& bindings)
        {
            std::string out;
            size_t i = 0;
            while (i < text.size())
            {
                if (!isIdentifierChar(text[i]))
                {
                    out += text[i++];
                    continue;
                }
                size_t end = i;
                while (end < text.size() && isIdentifierChar(text[end])) ++end;
                const std::string word = text.substr(i, end - i);
                auto it = bindings.find(word);
                std::string bound = it != bindings.end() ? it->second : word;
                // MYT-499: with T bound to `Apple?`, `T?` is `Apple?` and
                // `T[]` is `Apple[]`.
                if (!bound.empty() && bound.back() == '?' && end < text.size() &&
                    (text[end] == '?' || text[end] == '['))
                {
                    bound.pop_back();
                }
                out += bound;
                i = end;
            }
            return out;
        }

        // The GenericType the parser builds for `text`: a primitive, a class
        // or type-parameter name with type arguments, `E[]` as Array<E>, and a
        // trailing `?` as nullable.
        std::shared_ptr<ast::GenericType> typeFromText(const std::string& raw)
        {
            std::string text = trimmed(raw);
            bool nullable = false;
            if (!text.empty() && text.back() == '?')
            {
                nullable = true;
                text = trimmed(text.substr(0, text.size() - 1));
            }
            std::shared_ptr<ast::GenericType> type;
            if (text.size() > 2 && text.compare(text.size() - 2, 2, "[]") == 0)
            {
                type = std::make_shared<ast::GenericType>(
                    "Array", std::vector<std::shared_ptr<ast::GenericType>>{typeFromText(text.substr(0, text.size() - 2))});
            }
            else if (text == "int" || text == "float" || text == "bool" || text == "string")
            {
                type = std::make_shared<ast::GenericType>(::types::TypeConversionUtils::stringToValueType(text));
            }
            else if (text.find('<') == std::string::npos)
            {
                type = std::make_shared<ast::GenericType>(text);
            }
            else
            {
                std::vector<std::shared_ptr<ast::GenericType>> args;
                for (const auto& arg : typeArgumentsOf(text))
                {
                    args.push_back(typeFromText(arg));
                }
                type = std::make_shared<ast::GenericType>(trimmed(text.substr(0, text.find('<'))), args);
            }
            type->setNullable(nullable);
            return type;
        }

        // What `parent`'s type parameters stand for in `child`'s extends
        // clause, seen through `childBindings` (the bindings of `child`'s own
        // type parameters further down the chain).
        Bindings parentBindings(const ast::ClassNode* child, const ast::ClassNode* parent,
                                const Bindings& childBindings)
        {
            Bindings out;
            const auto args = typeArgumentsOf(child->getParentClassName());
            const auto& params = parent->getGenericParameters();
            for (size_t i = 0; i < params.size() && i < args.size(); ++i)
            {
                out[params[i].name] = substituteText(args[i], childBindings);
            }
            return out;
        }

        // `field` itself, or a copy whose type is seen through `bindings`.
        const ast::FieldNode* seenThrough(const ast::FieldNode* field, const Bindings& bindings,
                                          std::vector<std::unique_ptr<ast::FieldNode>>& substituted)
        {
            auto declared = field->getGenericType();
            if (bindings.empty() || !declared) return field;
            const std::string text = declared->toString();
            const std::string seen = substituteText(text, bindings);
            if (seen == text) return field;
            substituted.push_back(std::make_unique<FieldNode>(
                field->getName(), typeFromText(seen), nullptr, /*isStatic*/ false,
                field->getIsFinal(), field->getAccessModifier()));
            return substituted.back().get();
        }
    }

    std::vector<const ast::FieldNode*>
    LombokPolicy::collectInheritedInstanceFields(
        const ast::ClassNode* node, const ClassRegistry& registry,
        std::vector<std::unique_ptr<ast::FieldNode>>& substituted)
    {
        // Walk up collecting each ancestor's own fields, then reverse so the
        // ordering runs ancestor-first (matches constructor parameter order
        // where parent fields precede the child's own fields).
        std::vector<std::vector<const ast::FieldNode*>> perLevel;
        const ast::ClassNode* current = node;
        Bindings bindings;
        while (current && current->hasParentClass())
        {
            // MYT-498: a generic parent ("Base<Engine>") is registered as Base.
            const std::string parentName =
                ::types::TypeConversionUtils::extractBaseTypeName(current->getParentClassName());
            if (parentName == "Object") break;
            auto it = registry.find(parentName);
            if (it == registry.end()) break;   // cross-module parent: stop here.
            const ast::ClassNode* parent = it->second;
            bindings = parentBindings(current, parent, bindings);
            std::vector<const ast::FieldNode*> level;
            for (const auto* field : collectOwnInstanceFields(parent))
            {
                level.push_back(seenThrough(field, bindings, substituted));
            }
            perLevel.push_back(std::move(level));
            current = parent;
        }

        std::vector<const ast::FieldNode*> result;
        for (auto level = perLevel.rbegin(); level != perLevel.rend(); ++level)
        {
            for (const auto* f : *level) result.push_back(f);
        }
        return result;
    }

    std::vector<value::ParameterType> LombokPolicy::toParameterTypes(
        const std::vector<const ast::FieldNode*>& fields)
    {
        std::vector<value::ParameterType> types;
        types.reserve(fields.size());
        for (const auto* field : fields)
        {
            types.push_back(detail::fieldToParameterType(field));
        }
        return types;
    }
}
