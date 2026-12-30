#pragma once

// Types as text in the Lombok synthesis: an extends clause and a bound are
// strings, and a generated member needs them with type parameters replaced.
// Header-only `inline` functions, as in LombokAstBuilders.hpp.

#include "../../../ast/GenericType.hpp"
#include "../../../types/TypeConversionUtils.hpp"

#include <cctype>
#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace optimizer::passes::lombok::detail
{
    // MYT-498: the type-parameter bindings of a class, as type text
    // ("T" -> "Engine").
    using Bindings = std::unordered_map<std::string, std::string>;

    inline std::string trimmed(const std::string& s)
    {
        const size_t start = s.find_first_not_of(" \t");
        if (start == std::string::npos) return "";
        return s.substr(start, s.find_last_not_of(" \t") - start + 1);
    }

    // "Base<Engine, List<Num>>" -> {"Engine", "List<Num>"}.
    inline std::vector<std::string> typeArgumentsOf(const std::string& spelled)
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

    inline bool isIdentifierChar(char c)
    {
        return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
    }

    // Replaces each whole identifier of `text` that `bindings` binds.
    inline std::string substituteText(const std::string& text, const Bindings& bindings)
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

    // Whether `name` is one of the identifiers of `text`.
    inline bool mentions(const std::string& text, const std::string& name)
    {
        return substituteText(text, {{name, "?"}}) != text;
    }

    // The GenericType the parser builds for `text`: a primitive, a class
    // or type-parameter name with type arguments, `E[]` as Array<E>, and a
    // trailing `?` as nullable.
    inline std::shared_ptr<ast::GenericType> typeFromText(const std::string& raw)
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
}
