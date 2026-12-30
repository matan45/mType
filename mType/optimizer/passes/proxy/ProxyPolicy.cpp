#include "ProxyPolicy.hpp"
#include "../../../ast/nodes/classes/InterfaceNode.hpp"
#include "../../../ast/nodes/functions/FunctionNode.hpp"
#include "../../../ast/nodes/statements/ProgramNode.hpp"

namespace optimizer::passes::proxy
{
    using ast::nodes::classes::InterfaceNode;
    using ast::nodes::functions::FunctionNode;

    bool ProxyPolicy::isRequested(const InterfaceNode& iface)
    {
        for (const auto& annotation : iface.getAnnotations())
        {
            if (annotation && annotation->getName() == MARKER) return true;
        }
        return false;
    }

    bool ProxyPolicy::collect(const InterfaceNode& iface, const InterfaceMap& interfaces,
                              std::unordered_set<std::string>& visited, std::vector<ProxyMethod>& out)
    {
        if (!visited.insert(iface.getName()).second) return true;  // reached twice (a diamond): once
        if (iface.isGeneric()) return false;
        for (const auto& node : iface.getMethods())
        {
            const auto* function = dynamic_cast<const FunctionNode*>(node.get());
            if (!function || function->getIsAsync() || function->isGeneric()) return false;
            out.push_back(ProxyMethod{ function, iface.getName() });
        }
        for (const auto& parentName : iface.getExtendedInterfaces())
        {
            // A generic parent ("Comparable<Int>") or one from an import is
            // not in the map: outside version 1.
            auto parent = interfaces.find(parentName);
            if (parent == interfaces.end() || !collect(*parent->second, interfaces, visited, out)) return false;
        }
        return true;
    }

    const InterfaceNode* ProxyPolicy::firstProxied(const std::vector<const ast::nodes::statements::ProgramNode*>& programs)
    {
        InterfaceMap interfaces;
        std::vector<const InterfaceNode*> requested;
        for (const auto* program : programs)
        {
            for (const auto& statement : program->getStatements())
            {
                const auto* iface = dynamic_cast<const InterfaceNode*>(statement.get());
                if (!iface) continue;
                interfaces.emplace(iface->getName(), iface);
                if (isRequested(*iface)) requested.push_back(iface);
            }
        }
        for (const auto* iface : requested)
        {
            if (methodsToForward(*iface, interfaces)) return iface;
        }
        return nullptr;
    }

    std::optional<std::vector<ProxyMethod>> ProxyPolicy::methodsToForward(const InterfaceNode& iface,
                                                                          const InterfaceMap& interfaces)
    {
        std::vector<ProxyMethod> methods;
        std::unordered_set<std::string> visited;
        if (!collect(iface, interfaces, visited, methods) || methods.empty()) return std::nullopt;

        std::unordered_set<std::string> signatures;
        for (const auto& method : methods)
        {
            const std::string key =
                method.function->getName() + "/" + std::to_string(method.function->getParameterCount());
            if (!signatures.insert(key).second) return std::nullopt;
        }
        return methods;
    }
}
