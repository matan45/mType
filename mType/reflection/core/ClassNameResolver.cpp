#include "ClassNameResolver.hpp"
#include <cctype>
#include <cstddef>
#include <utility>
#include <vector>
#include "ReflectionContext.hpp"
#include "ReflectionErrors.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassRegistry.hpp"
#include "../../types/ReifiedTypeRegistry.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../types/TypeDescriptors.hpp"
#include "../../types/UnifiedType.hpp"

namespace reflection
{
    // Moved from ReflectionNatives_Class.cpp (MYT-543).
    namespace
    {
        std::string trim(const std::string& s)
        {
            size_t start = 0;
            while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start])))
            {
                ++start;
            }
            size_t end = s.size();
            while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1])))
            {
                --end;
            }
            return s.substr(start, end - start);
        }

        // Parse a type expression like "Box", "Box<Int>", or
        // "Map<String, List<Int>>" into its base name and a list of argument
        // substrings (full substrings so nested generics can be recursively
        // parsed). Tolerates whitespace; throws on unbalanced brackets or empty
        // arguments.
        // MYT-541: a malformed name is a ClassNotFoundException, as in Java.
        [[noreturn]] void invalidTypeName(const std::shared_ptr<environment::Environment>& env,
                                          const std::string& detail)
        {
            ReflectionErrors::raise(env, ReflectionErrors::Kind::ClassNotFound, "Invalid type name: " + detail);
        }

        std::pair<std::string, std::vector<std::string>> parseTypeNameArgs(
            const std::string& input, const std::shared_ptr<environment::Environment>& env)
        {
            std::string s = trim(input);
            if (s.empty())
            {
                invalidTypeName(env, "empty string");
            }

            size_t ltPos = s.find('<');
            if (ltPos == std::string::npos)
            {
                return {s, {}};
            }

            std::string base = trim(s.substr(0, ltPos));
            if (base.empty())
            {
                invalidTypeName(env, "missing base name in '" + input + "'");
            }

            if (s.back() != '>')
            {
                invalidTypeName(env, "unbalanced angle brackets in '" + input + "'");
            }

            std::string body = s.substr(ltPos + 1, s.size() - ltPos - 2);

            std::vector<std::string> args;
            int depth = 0;
            size_t argStart = 0;
            for (size_t i = 0; i < body.size(); ++i)
            {
                char c = body[i];
                if (c == '<')
                {
                    ++depth;
                }
                else if (c == '>')
                {
                    --depth;
                    if (depth < 0)
                    {
                        invalidTypeName(env, "unbalanced angle brackets in '" + input + "'");
                    }
                }
                else if (c == ',' && depth == 0)
                {
                    std::string piece = trim(body.substr(argStart, i - argStart));
                    if (piece.empty())
                    {
                        invalidTypeName(env, "empty type argument in '" + input + "'");
                    }
                    args.push_back(std::move(piece));
                    argStart = i + 1;
                }
            }

            if (depth != 0)
            {
                invalidTypeName(env, "unbalanced angle brackets in '" + input + "'");
            }

            std::string lastPiece = trim(body.substr(argStart));
            if (lastPiece.empty())
            {
                invalidTypeName(env, "empty type argument in '" + input + "'");
            }
            args.push_back(std::move(lastPiece));

            return {std::move(base), std::move(args)};
        }

        ::types::UnifiedTypePtr resolveToReifiedType(
            const std::string& typeExpr,
            const std::shared_ptr<environment::Environment>& env);

        // MYT-599: an array type expression ("Num[]", "int[][]", "Box<Int>[]")
        // as it appears inside type arguments (`Box<Num[]>`). Reflection has
        // no Class for an array, but the closed generic around it still needs
        // its argument as a reified type: the element resolves like any other
        // type (or as a primitive) and is wrapped once per dimension.
        ::types::UnifiedTypePtr resolveArrayType(
            const std::string& elementExpr,
            int dimensions,
            const std::shared_ptr<environment::Environment>& env)
        {
            const value::ValueType elementValueType = ::types::TypeConversionUtils::stringToValueType(elementExpr);
            ::types::UnifiedTypePtr type =
                (elementValueType == value::ValueType::OBJECT || elementValueType == value::ValueType::VOID)
                    ? resolveToReifiedType(elementExpr, env)
                    : ::types::UnifiedType::primitive(elementValueType);

            for (int i = 0; i < dimensions; ++i)
            {
                type = ::types::UnifiedType::arrayOf(type);
            }
            return env->getClassRegistry()->getReifiedTypeRegistry()->intern(type);
        }

        // Recursively resolve a type expression string to a canonically-
        // interned UnifiedTypePtr. Verifies each subterm's base resolves so
        // errors surface at the precise missing-type level (e.g. "Class not
        // found: NotAType" even when nested inside "Box<NotAType>").
        ::types::UnifiedTypePtr resolveToReifiedType(
            const std::string& typeExpr,
            const std::shared_ptr<environment::Environment>& env)
        {
            auto [elementExpr, dimensions] = ::types::ArrayTypeParser::parseArrayTypeName(trim(typeExpr));
            if (dimensions > 0)
            {
                return resolveArrayType(trim(elementExpr), dimensions, env);
            }

            auto [baseName, argStrings] = parseTypeNameArgs(typeExpr, env);

            auto baseDef = env->findClass(baseName);
            if (!baseDef)
            {
                ReflectionErrors::raise(env, ReflectionErrors::Kind::ClassNotFound, "Class not found: " + baseName);
            }

            std::vector<::types::UnifiedTypePtr> argTypes;
            argTypes.reserve(argStrings.size());
            for (const auto& argStr : argStrings)
            {
                argTypes.push_back(resolveToReifiedType(argStr, env));
            }

            auto type = ::types::UnifiedType::classType(baseName, std::move(argTypes));
            return env->getClassRegistry()->getReifiedTypeRegistry()->intern(type);
        }
    }

    int64_t ClassNameResolver::resolve(ReflectionContext& context, const std::shared_ptr<environment::Environment>& env,
                                       const std::string& typeName)
    {
        // MYT-600: an array type ("Num[]", "int[][]", "Box<Int>[]") gets an
        // array mirror. Its element must resolve like any other type name.
        if (::types::TypeConversionUtils::hasArraySuffix(trim(typeName)))
        {
            return context.getOrCreateArrayClassHandle(resolveToReifiedType(typeName, env));
        }

        // Closed (parameterized) form: e.g. "Box<Int>" or "Map<String, List<Int>>".
        // Parse, recursively resolve each type argument, intern through the
        // ReifiedTypeRegistry, and mint a closed handle distinct from the open
        // "Box" handle.
        if (typeName.find('<') != std::string::npos)
        {
            auto reified = resolveToReifiedType(typeName, env);
            auto baseDef = env->findClass(reified->getName());
            if (!baseDef)
            {
                // Defensive: resolveToReifiedType already verifies, but
                // interning could normalize the name.
                ReflectionErrors::raise(env, ReflectionErrors::Kind::ClassNotFound,
                                        "Class not found: " + reified->getName());
            }
            return context.getOrCreateClosedClassHandle(baseDef, reified);
        }

        auto classDef = env->findClass(typeName);
        if (!classDef)
        {
            ReflectionErrors::raise(env, ReflectionErrors::Kind::ClassNotFound, "Class not found: " + typeName);
        }
        return context.getOrCreateClassHandle(classDef);
    }
}
