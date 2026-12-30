#include "OptimizationService.hpp"
#include "../optimizer/Optimizer.hpp"
#include "../optimizer/OptimizationConfig.hpp"
#include "../optimizer/passes/annotation_folding/AnnotationConstantResolver.hpp"

namespace services
{
    OptimizationService::OptimizationService()
    {
        optimizer = std::make_unique<optimizer::Optimizer>(
            optimizer::OptimizationConfig::forRelease()
        );
    }

    OptimizationService::~OptimizationService() = default;

    std::unique_ptr<ast::ASTNode> OptimizationService::applyOptimizations(
        std::unique_ptr<ast::ASTNode> ast,
        std::shared_ptr<environment::Environment> environment)
    {
        // MYT-376: the passes build new nodes, and leave out the arguments of
        // annotations that are still expressions.
        optimizer::passes::annotation_folding::AnnotationConstantResolver::resolve(ast.get());

        if (!optimizer)
        {
            return ast;
        }

        return optimizer->optimize(std::move(ast), environment);
    }
}
