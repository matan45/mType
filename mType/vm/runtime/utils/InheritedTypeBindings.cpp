#include "InheritedTypeBindings.hpp"

#include <algorithm>
#include <cctype>
#include <unordered_map>
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../value/ObjectInstance.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        using runtimeTypes::klass::ClassDefinition;
        using Bindings = std::unordered_map<std::string, std::string>;

        bool declares(const ClassDefinition& scope, const std::string& name)
        {
            const auto& parameters = scope.getGenericParameters();
            return std::any_of(parameters.begin(), parameters.end(),
                               [&](const auto& parameter) { return parameter.name == name; });
        }

        const std::string* find(const Bindings& bindings, const std::string& name)
        {
            const auto it = bindings.find(name);
            return it == bindings.end() || it->second.empty() ? nullptr : &it->second;
        }

        // `type`, written with the type parameters of `scope`, with `bindings`
        // put in for them. nullopt when it is a parameter without a binding;
        // inside a longer type (`Bag<T>`) such a name stays as written.
        std::optional<std::string> substitute(const std::string& type, const ClassDefinition& scope,
                                              const Bindings& bindings)
        {
            if (declares(scope, type))
            {
                const auto* bound = find(bindings, type);
                return bound ? std::optional<std::string>(*bound) : std::nullopt;
            }
            std::string result;
            for (size_t i = 0; i < type.size();)
            {
                size_t end = i;
                while (end < type.size() && (std::isalnum(static_cast<unsigned char>(type[end])) || type[end] == '_'))
                {
                    ++end;
                }
                if (end == i)
                {
                    result += type[i++];
                    continue;
                }
                const std::string name = type.substr(i, end - i);
                const auto* bound = declares(scope, name) ? find(bindings, name) : nullptr;
                result += bound ? *bound : name;
                i = end;
            }
            return result;
        }

        // `parameter` of `ownerName` as `scope`, the owner or a class below it,
        // writes it.
        std::optional<std::string> writtenIn(const ClassDefinition& scope, const std::string& ownerName,
                                             const std::string& parameter)
        {
            if (scope.getName() == ownerName)
            {
                return declares(scope, parameter) ? std::optional<std::string>(parameter) : std::nullopt;
            }
            const auto parent = scope.getParentClass();
            const auto above = parent ? writtenIn(*parent, ownerName, parameter) : std::nullopt;
            return above ? substitute(*above, *parent, scope.getParentTypeSubstitutionMap()) : std::nullopt;
        }
    }

    std::optional<std::string> inheritedTypeArgument(const runtimeTypes::klass::ObjectInstance& receiver,
                                                     const std::string& ownerName, const std::string& parameter)
    {
        const auto* receiverClass = receiver.getClassDefinitionRaw();
        const auto written = receiverClass ? writtenIn(*receiverClass, ownerName, parameter) : std::nullopt;
        return written ? substitute(*written, *receiverClass, receiver.getGenericTypeBindings()) : std::nullopt;
    }
}
