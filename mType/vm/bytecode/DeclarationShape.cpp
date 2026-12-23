#include "DeclarationShape.hpp"
#include "../../ast/utils/InterfaceShape.hpp"
#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <string>
#include <vector>

namespace vm::bytecode
{
    namespace
    {
        using Program = BytecodeProgram;
        using Names = ast::utils::InterfaceShape::Names;

        uint64_t hashOf(const std::string& text)
        {
            uint64_t hash = 14695981039346656037ull;  // FNV-1a
            for (const char c : text)
            {
                hash = (hash ^ static_cast<unsigned char>(c)) * 1099511628211ull;
            }
            return hash == 0 ? 1 : hash;
        }

        std::string flags(std::initializer_list<bool> values)
        {
            std::string text;
            for (const bool value : values) text += value ? '1' : '0';
            return text + ";";
        }

        std::string typeList(const std::vector<std::string>& types, const Names& names)
        {
            std::string text = "(";
            for (const auto& type : types) text += ast::utils::InterfaceShape::spelled(type, names) + ",";
            return text + ")";
        }

        std::string nullableList(const std::vector<bool>& nullable)
        {
            std::string text;
            for (size_t i = 0; i < nullable.size(); ++i)
            {
                if (nullable[i]) text += std::to_string(i) + "?";
            }
            return text;
        }

        // The type parameters by position, with their bounds; adds them to `names`.
        std::string typeParameters(const std::vector<std::string>& parameters,
                                   const std::vector<std::vector<std::string>>& bounds,
                                   const std::string& prefix, Names& names)
        {
            for (size_t i = 0; i < parameters.size(); ++i) names[parameters[i]] = prefix + std::to_string(i);
            std::string text = "<" + std::to_string(parameters.size());
            for (const auto& bound : bounds) text += typeList(bound, names);
            return text + ">";
        }

        std::string fieldText(const Program::FieldMetadata& field, const Names& names)
        {
            return "f " + field.name + ":" + ast::utils::InterfaceShape::spelled(field.type, names) +
                   std::to_string(field.nullability) +
                   flags({field.isStatic, field.isFinal, field.isPrivate, field.isProtected});
        }

        std::string methodText(const Program::MethodMetadata& method, Names names)
        {
            std::string text = "m " + method.name +
                typeParameters(method.typeParameters, method.typeParameterBounds, "#m", names);
            text += typeList(method.parameterTypes, names) + nullableList(method.parameterNullable) + ":" +
                    ast::utils::InterfaceShape::spelled(method.returnType, names);
            return text + flags({method.returnNullable, method.isStatic, method.isFinal, method.isPrivate,
                                 method.isProtected, method.isAbstract, method.isAsync});
        }

        std::string methodText(const Program::InterfaceMethodSignature& method, Names names)
        {
            std::string text = "m " + method.name +
                typeParameters(method.genericTypeParameters, method.genericTypeParameterBounds, "#m", names);
            text += typeList(method.parameterTypes, names) + nullableList(method.parameterNullable) + ":" +
                    ast::utils::InterfaceShape::spelled(method.returnType, names);
            return text + flags({method.returnNullable, method.isAsync});
        }
    }

    uint64_t DeclarationShape::of(const Program::ClassMetadata& metadata)
    {
        Names names;
        std::string text = "class" + typeParameters(metadata.genericParameters, metadata.genericParameterBounds, "#", names);
        text += ast::utils::InterfaceShape::spelled(metadata.parentClassName, names) +
                typeList(metadata.implementedInterfaces, names) + std::to_string(metadata.visibility) +
                flags({metadata.isAbstract, metadata.isFinal, metadata.isValueClass});
        for (const auto* fields : {&metadata.instanceFields, &metadata.staticFields})
        {
            for (const auto& field : *fields) text += fieldText(field, names);
        }
        for (const auto* methods : {&metadata.instanceMethods, &metadata.staticMethods})
        {
            for (const auto& method : *methods) text += methodText(method, names);
        }
        for (const auto& constructor : metadata.constructors)
        {
            text += "c " + typeList(constructor.parameterTypes, names) + std::to_string(constructor.access) + ";";
        }
        return hashOf(text);
    }

    uint64_t DeclarationShape::of(const Program::InterfaceMetadata& metadata)
    {
        Names names;
        std::string text = "interface" +
            typeParameters(metadata.genericParameters, metadata.genericParameterBounds, "#", names);
        text += typeList(metadata.extendsInterfaces, names) + flags({metadata.isFinal});
        std::vector<std::string> methods;
        for (const auto& method : metadata.methods) methods.push_back(methodText(method, names));
        std::sort(methods.begin(), methods.end());
        for (const auto& method : methods) text += method;
        return hashOf(text);
    }
}
