#include "TypeNameResolver.hpp"
#include <cctype>
#include <cstddef>
#include <utility>
#include <vector>
#include "ReflectionErrors.hpp"
#include "TypeMirrorRecord.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassRegistry.hpp"
#include "../../types/ReifiedTypeRegistry.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../types/TypeDescriptors.hpp"

// MYT-544: moved from ClassNameResolver (MYT-543), with interfaces,
// primitives and `void`.
namespace reflection
{
    namespace
    {
        using EnvPtr = std::shared_ptr<environment::Environment>;

        std::string trim(const std::string& s)
        {
            size_t start = 0;
            while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
            size_t end = s.size();
            while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
            return s.substr(start, end - start);
        }

        // MYT-541: a malformed name is a ClassNotFoundException, as in Java.
        [[noreturn]] void invalidTypeName(const EnvPtr& env, const std::string& detail)
        {
            ReflectionErrors::raise(env, ReflectionErrors::Kind::ClassNotFound, "Invalid type name: " + detail);
        }

        // "Map<String, List<Int>>" -> ("Map", {"String", "List<Int>"}).
        std::vector<std::string> splitArguments(const std::string& body, const std::string& input, const EnvPtr& env)
        {
            std::vector<std::string> args;
            int depth = 0;
            size_t argStart = 0;
            for (size_t i = 0; i <= body.size(); ++i)
            {
                const char c = i < body.size() ? body[i] : ',';
                if (c == '<') ++depth;
                if (c == '>' && --depth < 0) invalidTypeName(env, "unbalanced angle brackets in '" + input + "'");
                if (c != ',' || depth != 0) continue;
                std::string piece = trim(body.substr(argStart, i - argStart));
                if (piece.empty()) invalidTypeName(env, "empty type argument in '" + input + "'");
                args.push_back(std::move(piece));
                argStart = i + 1;
            }
            if (depth != 0) invalidTypeName(env, "unbalanced angle brackets in '" + input + "'");
            return args;
        }

        std::pair<std::string, std::vector<std::string>> parseTypeNameArgs(const std::string& input, const EnvPtr& env)
        {
            const std::string s = trim(input);
            if (s.empty()) invalidTypeName(env, "empty string");
            const size_t ltPos = s.find('<');
            if (ltPos == std::string::npos) return {s, {}};
            std::string base = trim(s.substr(0, ltPos));
            if (base.empty()) invalidTypeName(env, "missing base name in '" + input + "'");
            if (s.back() != '>') invalidTypeName(env, "unbalanced angle brackets in '" + input + "'");
            return {std::move(base), splitArguments(s.substr(ltPos + 1, s.size() - ltPos - 2), input, env)};
        }

        ::types::UnifiedTypePtr intern(const ::types::UnifiedTypePtr& type, const EnvPtr& env)
        {
            return env->getClassRegistry()->getReifiedTypeRegistry()->intern(type);
        }

        ::types::UnifiedTypePtr resolveNamed(const std::string& typeExpr, const EnvPtr& env);

        // "Num[]", "int[][]", "Box<Int>[]": the element resolves like any
        // type or as a primitive, wrapped once per dimension.
        ::types::UnifiedTypePtr resolveArray(const std::string& elementExpr, int dimensions, const EnvPtr& env)
        {
            const value::ValueType elementValueType = ::types::TypeConversionUtils::stringToValueType(elementExpr);
            ::types::UnifiedTypePtr type =
                (elementValueType == value::ValueType::OBJECT || elementValueType == value::ValueType::VOID)
                    ? resolveNamed(elementExpr, env)
                    : ::types::UnifiedType::primitive(elementValueType);
            for (int i = 0; i < dimensions; ++i)
            {
                type = ::types::UnifiedType::arrayOf(type);
            }
            return intern(type, env);
        }

        // A class or interface type (with resolved arguments), or an array.
        ::types::UnifiedTypePtr resolveNamed(const std::string& typeExpr, const EnvPtr& env)
        {
            auto [elementExpr, dimensions] = ::types::ArrayTypeParser::parseArrayTypeName(trim(typeExpr));
            if (dimensions > 0)
            {
                return resolveArray(trim(elementExpr), dimensions, env);
            }
            auto [baseName, argStrings] = parseTypeNameArgs(typeExpr, env);
            const bool declared = env->findClass(baseName) || env->findInterface(baseName);
            // MYT-653: the built-in Promise<T> has no class or interface
            // behind it; one the program declares wins. Its one argument may
            // be void (an async method with no result).
            const bool promise = !declared && baseName == BUILTIN_PROMISE_NAME;
            if (!declared && !promise)
            {
                ReflectionErrors::raise(env, ReflectionErrors::Kind::ClassNotFound, "Class not found: " + baseName);
            }
            if (promise && argStrings.size() > 1)
            {
                invalidTypeName(env, "Promise takes one type argument in '" + trim(typeExpr) + "'");
            }
            std::vector<::types::UnifiedTypePtr> argTypes;
            argTypes.reserve(argStrings.size());
            for (const auto& argStr : argStrings)
            {
                argTypes.push_back(promise && trim(argStr) == "void" ? ::types::UnifiedType::voidType()
                                                                     : resolveNamed(argStr, env));
            }
            return intern(::types::UnifiedType::classType(baseName, std::move(argTypes)), env);
        }
    }

    bool TypeNameResolver::isPrimitiveName(const std::string& name)
    {
        const std::string s = trim(name);
        return s == "int" || s == "float" || s == "bool" || s == "string" || s == "void";
    }

    ::types::UnifiedTypePtr TypeNameResolver::resolve(const std::string& typeName, const EnvPtr& env)
    {
        const std::string s = trim(typeName);
        if (s == "void")
        {
            return ::types::UnifiedType::voidType();
        }
        if (isPrimitiveName(s))
        {
            return ::types::UnifiedType::primitive(::types::TypeConversionUtils::stringToValueType(s));
        }
        return resolveNamed(s, env);
    }
}
