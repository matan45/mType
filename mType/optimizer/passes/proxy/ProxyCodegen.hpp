#pragma once

#include "ProxyPolicy.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/NodeClassesDeclaration.hpp"
#include "../../../errors/SourceLocation.hpp"
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace ast::nodes::classes
{
    class ClassNode;
    class InterfaceNode;
}

namespace optimizer::passes::proxy
{
    /**
     * @brief MYT-561: builds the proxy class of an interface
     *
     * For `interface Greeter { function greet(string name): string; function reset(): void; }`:
     *
     *     class $Proxy$Greeter implements Greeter {
     *         private final InvocationHandler h;
     *         private final Method[] methods;
     *         public constructor(InvocationHandler h) {
     *             this.h = h;
     *             this.methods = Proxy::_methodsOf(["Greeter", "Greeter"], ["greet", "reset"], [1, 0]);
     *         }
     *         public function greet(string name): string {
     *             return (string) Proxy::_checkReturn(this.h.invoke(this, this.methods[0], [name]), "Greeter.greet");
     *         }
     *         public function reset(): void {
     *             this.h.invoke(this, this.methods[1], []);
     *         }
     *     }
     *
     * A nullable return type (`Greeter?`) skips _checkReturn: `return (Greeter) this.h.invoke(...)`.
     * The names come from constants/StdlibContract.hpp (stdlib::reflect).
     */
    class ProxyCodegen
    {
    public:
        static std::string proxyClassName(const std::string& interfaceName);

        static std::unique_ptr<ast::nodes::classes::ClassNode> buildProxyClass(
            const ast::nodes::classes::InterfaceNode& iface, const std::vector<ProxyMethod>& methods);

    private:
        static std::unique_ptr<ast::ASTNode> buildConstructor(const std::vector<ProxyMethod>& methods,
                                                              const errors::SourceLocation& at);
        static std::unique_ptr<ast::ASTNode> buildForwarder(const ProxyMethod& method, size_t index,
                                                            const std::string& interfaceName);
    };
}
