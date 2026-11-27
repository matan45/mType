#include "TypeNames.hpp"

#include "../../../mType/ast/GenericType.hpp"

#include <utility>
#include <vector>

namespace mtype::lsp::analysis
{
    namespace
    {
        using ::types::UnifiedType;
        using ::types::UnifiedTypePtr;

        std::string trimmed(const std::string& text)
        {
            const auto first = text.find_first_not_of(" \t");
            if (first == std::string::npos) return {};
            const auto last = text.find_last_not_of(" \t");
            return text.substr(first, last - first + 1);
        }

        bool endsWithArraySuffix(const std::string& spelling)
        {
            return spelling.size() >= 2 && spelling.compare(spelling.size() - 2, 2, "[]") == 0;
        }

        // A name segment never carries type syntax.
        bool isPlainName(const std::string& name)
        {
            return !name.empty() && name.find_first_of("<>[],?") == std::string::npos;
        }

        // "A, B<C, D>, E[]" -> {"A", " B<C, D>", " E[]"}; false when the
        // brackets don't balance.
        bool splitTopLevel(const std::string& text, std::vector<std::string>& parts)
        {
            int depth = 0;
            std::size_t start = 0;
            for (std::size_t i = 0; i < text.size(); ++i) {
                const char c = text[i];
                if (c == '<' || c == '[') {
                    ++depth;
                } else if (c == '>' || c == ']') {
                    if (--depth < 0) return false;
                } else if (c == ',' && depth == 0) {
                    parts.push_back(text.substr(start, i - start));
                    start = i + 1;
                }
            }
            if (depth != 0) return false;
            parts.push_back(text.substr(start));
            return true;
        }

        // `spelling` ends with '>'.
        UnifiedTypePtr parseParameterized(const std::string& spelling)
        {
            const auto open = spelling.find('<');
            if (open == std::string::npos) return nullptr;
            const std::string name = trimmed(spelling.substr(0, open));
            if (!isPlainName(name)) return nullptr;

            std::vector<std::string> parts;
            if (!splitTopLevel(spelling.substr(open + 1, spelling.size() - open - 2), parts)) {
                return nullptr;
            }
            std::vector<UnifiedTypePtr> args;
            args.reserve(parts.size());
            for (const auto& part : parts) {
                auto arg = unifiedTypeFromTypeName(part);
                if (!arg) return nullptr;
                args.push_back(std::move(arg));
            }
            return UnifiedType::classType(name, std::move(args));
        }

        bool isSubstitutable(const UnifiedType& type)
        {
            // An element-less array would make getElementType() throw.
            if (type.isArray()) return !type.getTypeArguments().empty();
            return type.isClass() || type.isInterface() || type.isGenericParameter();
        }
    }

    UnifiedTypePtr unifiedTypeFromTypeName(const std::string& typeName)
    {
        const std::string spelling = trimmed(typeName);
        if (spelling.empty()) return nullptr;

        if (spelling.back() == '?') {
            auto inner = unifiedTypeFromTypeName(spelling.substr(0, spelling.size() - 1));
            return inner ? inner->makeNullable() : nullptr;
        }
        // A trailing `[]` is always outside any `<...>` ("List<T[]>" ends
        // with '>'), so peeling it first gives `Box<Int>[]` -> Box<Int>[].
        if (endsWithArraySuffix(spelling)) {
            auto element = unifiedTypeFromTypeName(spelling.substr(0, spelling.size() - 2));
            return element ? UnifiedType::arrayOf(std::move(element)) : nullptr;
        }
        if (spelling.back() == '>') return parseParameterized(spelling);
        return isPlainName(spelling) ? UnifiedType::classType(spelling) : nullptr;
    }

    UnifiedTypePtr unifiedTypeOf(const ast::GenericType* type)
    {
        if (!type) return nullptr;
        if (auto parsed = unifiedTypeFromTypeName(type->toString())) return parsed;
        const std::string base = type->getBaseTypeName();
        return base.empty() ? nullptr : UnifiedType::classType(base);
    }

    value::ParameterType parameterTypeOf(const ast::GenericType* type)
    {
        if (!type) return value::ParameterType(value::ValueType::VOID);

        // Primitives live in the ValueType alternative; class names,
        // generic parameters and `Array` in the string one.
        if (!type->isGenericParameter()) {
            value::ParameterType primitive(type->getConcreteType());
            primitive.nullable = type->isNullable();
            return primitive;
        }

        std::string spelling = trimmed(type->toString());
        bool nullable = false;
        while (!spelling.empty() && spelling.back() == '?') {
            spelling.pop_back();
            nullable = true;
        }
        value::ParameterType parameter = endsWithArraySuffix(spelling)
            ? value::ParameterType::forArray(spelling)
            : value::ParameterType::forClass(spelling);
        parameter.nullable = nullable;
        return parameter;
    }

    std::string typeNameOf(const UnifiedTypePtr& type)
    {
        return type ? type->toString() : std::string{};
    }

    bool isArrayTypeName(const std::string& typeName)
    {
        std::string spelling = trimmed(typeName);
        while (!spelling.empty() && spelling.back() == '?') spelling.pop_back();
        return endsWithArraySuffix(trimmed(spelling));
    }

    UnifiedTypePtr substituteTypeArgs(const UnifiedTypePtr& type,
                                      const std::unordered_map<std::string, std::string>& typeArgs)
    {
        if (!type || typeArgs.empty() || !isSubstitutable(*type)) return type;

        UnifiedTypePtr result;
        if (type->isArray()) {
            result = UnifiedType::arrayOf(substituteTypeArgs(type->getElementType(), typeArgs));
        } else if (type->getTypeArguments().empty()) {
            const auto it = typeArgs.find(type->getName());
            if (it == typeArgs.end()) return type;
            result = unifiedTypeFromTypeName(it->second);
            if (!result) return type;
        } else {
            std::vector<UnifiedTypePtr> args;
            args.reserve(type->getTypeArguments().size());
            for (const auto& arg : type->getTypeArguments()) {
                args.push_back(substituteTypeArgs(arg, typeArgs));
            }
            result = type->isInterface()
                ? UnifiedType::interfaceType(type->getName(), std::move(args))
                : UnifiedType::classType(type->getName(), std::move(args));
        }
        return type->isNullable() ? result->makeNullable() : result;
    }
}
