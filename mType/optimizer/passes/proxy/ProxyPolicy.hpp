#pragma once

#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ast::nodes::classes
{
    class InterfaceNode;
}

namespace ast::nodes::functions
{
    class FunctionNode;
}

namespace ast::nodes::statements
{
    class ProgramNode;
}

namespace optimizer::passes::proxy
{
    /// MYT-561: one method a proxy class forwards, and the interface that
    /// declares it (whose Method mirror the handler receives).
    struct ProxyMethod
    {
        const ast::nodes::functions::FunctionNode* function = nullptr;
        std::string owner;
    };

    /// The interfaces declared at the top level of the program, by name.
    using InterfaceMap = std::unordered_map<std::string, const ast::nodes::classes::InterfaceNode*>;

    /**
     * @brief MYT-561: which interfaces get a proxy class, and what it forwards
     *
     * Version 1 (reflect/Proxy.mt): an interface marked @Proxyable, declared
     * in the program being compiled, not generic, whose methods are neither
     * async nor generic, that extends only interfaces declared in the same
     * program (their methods are forwarded too, each interface once), with at
     * least one method and no two methods of one name and parameter count
     * (the proxy finds each Method by name and count). Anything else gets no
     * proxy class, and Proxy::newProxyInstance raises IllegalArgumentException.
     */
    class ProxyPolicy
    {
    public:
        static constexpr const char* MARKER = "Proxyable";

        static bool isRequested(const ast::nodes::classes::InterfaceNode& iface);

        /// The methods the proxy of `iface` forwards: its own in declaration
        /// order, then each extended interface's; nullopt when `iface` is
        /// outside version 1.
        static std::optional<std::vector<ProxyMethod>> methodsToForward(
            const ast::nodes::classes::InterfaceNode& iface, const InterfaceMap& interfaces);

        /// The first interface of `programs` that gets a proxy class, which
        /// needs reflect/Proxy.mt; null when there is none.
        static const ast::nodes::classes::InterfaceNode* firstProxied(
            const std::vector<const ast::nodes::statements::ProgramNode*>& programs);

    private:
        static bool collect(const ast::nodes::classes::InterfaceNode& iface, const InterfaceMap& interfaces,
                            std::unordered_set<std::string>& visited, std::vector<ProxyMethod>& out);
    };
}
