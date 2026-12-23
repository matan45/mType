#include "InterfaceShape.hpp"
#include "../GenericType.hpp"
#include "../nodes/classes/InterfaceNode.hpp"
#include "../nodes/functions/FunctionNode.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <vector>

namespace ast::utils
{
    namespace
    {
        using Names = InterfaceShape::Names;

        bool isNameChar(char c)
        {
            return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '$';
        }

        // `text` without spaces, each name in `names` replaced by its meaning.
        std::string spelled(const std::string& text, const Names& names)
        {
            std::string result;
            for (size_t i = 0; i < text.size();)
            {
                size_t end = i;
                while (end < text.size() && isNameChar(text[end])) ++end;
                if (end == i)
                {
                    if (text[i] != ' ') result += text[i];
                    ++i;
                    continue;
                }
                const std::string name = text.substr(i, end - i);
                const auto it = names.find(name);
                result += it == names.end() ? name : it->second;
                i = end;
            }
            return result;
        }

        // The type parameters as "#0", "#1", ... behind `prefix`.
        void addTypeParameters(Names& names, const std::vector<GenericTypeParameter>& parameters,
                               const std::string& prefix)
        {
            for (size_t i = 0; i < parameters.size(); ++i)
            {
                names[parameters[i].name] = prefix + std::to_string(i);
            }
        }

        std::string methodShape(const nodes::functions::FunctionNode& method, Names names)
        {
            addTypeParameters(names, method.getGenericTypeParameters(), "#m");
            std::string shape = method.getName() + "<" + std::to_string(method.getGenericTypeParameters().size()) + ">(";
            for (const auto& [name, type] : method.getGenericParameters())
            {
                shape += (type ? spelled(type->toString(), names) : "void") + ",";
            }
            const auto returned = method.getGenericReturnType();
            shape += "):" + spelled(returned ? returned->toString()
                                             : ::types::TypeConversionUtils::getTypeDisplayName(method.getReturnType()),
                                    names);
            return method.getIsAsync() ? "async " + shape : shape;
        }
    }

    std::string InterfaceShape::of(const nodes::classes::InterfaceNode& interfaceNode, const Names& importedNames)
    {
        Names names = importedNames;
        addTypeParameters(names, interfaceNode.getGenericParameters(), "#");
        std::string shape = (interfaceNode.isFinal() ? "final <" : "<") +
                            std::to_string(interfaceNode.getGenericParameters().size()) + ">:";
        for (const auto& parent : interfaceNode.getExtendedInterfaces())
        {
            shape += spelled(parent, names) + ",";
        }
        std::vector<std::string> methods;
        for (const auto& member : interfaceNode.getMethods())
        {
            if (const auto* method = dynamic_cast<const nodes::functions::FunctionNode*>(member.get()))
            {
                methods.push_back(methodShape(*method, names));
            }
        }
        std::sort(methods.begin(), methods.end());
        for (const auto& method : methods) shape += ";" + method;
        return shape;
    }
}
