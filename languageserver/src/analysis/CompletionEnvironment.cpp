#include "CompletionEnvironment.hpp"

#include "AstPositionIndex.hpp"
#include "CompletionParse.hpp"
#include "EnvironmentMerge.hpp"
#include "SymbolRegistrationVisitor.hpp"

#include "../DocumentManager.hpp"

#include "../../../mType/ast/ASTNode.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/EnvironmentBuilder.hpp"
#include "../../../mType/optimizer/OptimizationConfig.hpp"
#include "../../../mType/optimizer/base/OptimizationContext.hpp"
#include "../../../mType/optimizer/passes/LombokSynthesisPass.hpp"

namespace mtype::lsp::analysis
{
    namespace
    {
        // The members DocumentManager::parseDocument synthesises for a good
        // parse (@Getter / @Setter / @Builder ...), so a Lombok class written
        // in the current text completes the same as after its next good parse.
        void synthesizeLombok(std::vector<std::unique_ptr<ast::ASTNode>>& roots,
                              const std::shared_ptr<environment::Environment>& env)
        {
            ::optimizer::OptimizationConfig config;
            ::optimizer::base::OptimizationContext context(env, config);
            ::optimizer::passes::LombokSynthesisPass pass;
            for (auto& node : roots) {
                if (node) node = pass.optimize(std::move(node), context);
            }
        }

        std::shared_ptr<environment::Environment> currentTextEnvironment(CompletionParseResult& parse,
                                                                         const std::string& uri)
        {
            auto env = ::environment::EnvironmentBuilder::createDefault();
            synthesizeLombok(parse.roots, env);
            SymbolRegistrationVisitor::registerPrograms(parse.roots, uri, env);
            return env;
        }

        std::shared_ptr<environment::Environment> overlayOf(CompletionParseResult& parse,
                                                            const std::string& uri,
                                                            const environment::Environment& base)
        {
            auto current = currentTextEnvironment(parse, uri);
            if (parse.variant != CompletionVariant::CutAndClose) {
                registerMissing(base, *current);
                return current;
            }
            auto overlay = ::environment::EnvironmentBuilder::createDefault();
            registerMissing(base, *overlay);
            registerMissing(*current, *overlay);
            return overlay;
        }
    }

    std::shared_ptr<environment::Environment> buildCompletionEnvironment(
        CompletionParseResult& parse,
        const std::string& uri,
        const environment::Environment& base)
    {
        std::shared_ptr<environment::Environment> overlay;
        try {
            overlay = overlayOf(parse, uri, base);
        } catch (...) {
            overlay = nullptr;
        }
        // LombokSynthesisPass::optimize hands back the same, edited root, but
        // re-find the placeholder rather than trust pointers into an AST a
        // pass has rewritten (scope bindings borrow from this path).
        parse.path = findPathTo(parse.roots, namesCompletionPlaceholder);
        return overlay;
    }
}
