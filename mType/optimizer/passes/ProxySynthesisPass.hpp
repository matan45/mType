#pragma once

#include "../base/OptimizationPass.hpp"
#include "../../ast/NodeClassesDeclaration.hpp"
#include <cstddef>
#include <memory>
#include <string>

namespace optimizer::passes
{
    /**
     * @brief MYT-561 (experimental): generates the proxy class of every
     * @Proxyable interface of the program (reflect/Proxy.mt)
     *
     * mType generates no code at run time: inline caches, field index maps and
     * escape analysis assume a class's shape is fixed once compiling ends. A
     * proxy is therefore an ordinary class, built here before bytecode
     * compilation as Lombok's builder classes are, so the interpreter, the
     * inline caches, the JIT and .mtc / .mtcLib output treat it like any
     * other class. Which interfaces qualify: proxy::ProxyPolicy; the class:
     * proxy::ProxyCodegen.
     *
     * Idempotent under the optimizer's fixed-point loop: an interface whose
     * proxy class is already in the program is skipped.
     */
    class ProxySynthesisPass : public base::OptimizationPass
    {
    private:
        size_t proxiesSynthesized = 0;

    public:
        ProxySynthesisPass();

        std::unique_ptr<ast::ASTNode> optimize(
            std::unique_ptr<ast::ASTNode> node,
            base::OptimizationContext& context) override;

        std::string getDescription() const override;
        void reportMetrics(OptimizationResult& result) const override;
        void reset() override;
    };
}
