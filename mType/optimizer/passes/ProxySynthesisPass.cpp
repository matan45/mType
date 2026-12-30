#include "ProxySynthesisPass.hpp"
#include <chrono>
#include <unordered_set>
#include <vector>

#include "proxy/ProxyCodegen.hpp"
#include "proxy/ProxyPolicy.hpp"

#include "../OptimizationResult.hpp"
#include "../base/OptimizationContext.hpp"
#include "../../ast/nodes/classes/ClassNode.hpp"
#include "../../ast/nodes/classes/InterfaceNode.hpp"
#include "../../ast/nodes/statements/ProgramNode.hpp"
#include "../../ast/utils/ImportClosure.hpp"

namespace optimizer::passes
{
    using ast::ASTNode;
    using ast::nodes::classes::ClassNode;
    using ast::nodes::classes::InterfaceNode;
    using ast::nodes::statements::ProgramNode;
    using proxy::InterfaceMap;
    using proxy::ProxyCodegen;
    using proxy::ProxyPolicy;

    ProxySynthesisPass::ProxySynthesisPass()
        : OptimizationPass("ProxySynthesis", base::PassType::TRANSFORMATION)
    {
        dependencies = {};
    }

    std::unique_ptr<ASTNode> ProxySynthesisPass::optimize(std::unique_ptr<ASTNode> node,
                                                          base::OptimizationContext& context)
    {
        proxiesSynthesized = 0;
        transformationCount = 0;
        auto startTime = std::chrono::high_resolution_clock::now();

        auto* program = dynamic_cast<ProgramNode*>(node.get());
        if (!program)
        {
            executionTime = std::chrono::milliseconds(0);
            return node;
        }

        // MYT-652: the interfaces and classes of imported modules too (an
        // imported @Proxyable interface had no proxy class).
        const auto programs = ast::utils::collectProgramClosure(program);
        InterfaceMap interfaces;
        std::unordered_set<std::string> classNames;
        for (const auto* module : programs)
        {
            for (const auto& stmt : module->getStatements())
            {
                if (const auto* iface = dynamic_cast<const InterfaceNode*>(stmt.get()))
                {
                    interfaces.emplace(iface->getName(), iface);
                }
                else if (const auto* classNode = dynamic_cast<const ClassNode*>(stmt.get()))
                {
                    classNames.insert(classNode->getClassName());
                }
            }
        }

        for (auto* module : programs)
        {
            std::vector<std::unique_ptr<ASTNode>> proxies;
            for (const auto& stmt : module->getStatements())  // program order: a deterministic class order
            {
                const auto* iface = dynamic_cast<const InterfaceNode*>(stmt.get());
                if (!iface || !ProxyPolicy::isRequested(*iface)) continue;
                if (classNames.count(ProxyCodegen::proxyClassName(iface->getName())) > 0) continue;
                const auto methods = ProxyPolicy::methodsToForward(*iface, interfaces);
                if (!methods) continue;  // outside version 1: Proxy::newProxyInstance explains
                proxies.push_back(ProxyCodegen::buildProxyClass(*iface, *methods));
            }

            // Appended after the walk (iterator safety), as Lombok's builders
            // are, to the module that declares the interface.
            for (auto& proxyClass : proxies)
            {
                module->addStatement(std::move(proxyClass));
                ++proxiesSynthesized;
            }
        }

        executionTime = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::high_resolution_clock::now() - startTime);
        transformationCount = proxiesSynthesized;
        if (transformationCount > 0)
        {
            context.setModified(true);
        }
        return node;
    }

    std::string ProxySynthesisPass::getDescription() const
    {
        return "Proxy Synthesis (MYT-561, experimental): generates the proxy class $Proxy$<I> of every "
               "@Proxyable interface; each method passes the call to an InvocationHandler.";
    }

    void ProxySynthesisPass::reportMetrics(OptimizationResult& result) const
    {
        PassMetrics metrics(getName(), transformationCount, executionTime, transformationCount > 0);
        result.addPassMetrics(metrics);
    }

    void ProxySynthesisPass::reset()
    {
        proxiesSynthesized = 0;
        transformationCount = 0;
        executionTime = std::chrono::milliseconds(0);
    }
}
