#pragma once
#include <unordered_map>
#include <utility>
#include <vector>
#include "NullFlowState.hpp"

namespace ast { class ASTNode; }

namespace vm::compiler::types
{
    /**
     * What NullFlowPreview has found about expressions, kept as long as the
     * types inferred with it (TypeInferenceEngine::InferenceScope). Each call
     * asks for the null states between its arguments several times, and so does
     * each call around it: `f(k = f(k = f(...)))` was looked at 2^n times.
     */
    class NullFlowMemo
    {
    public:
        // Whether `node` stores to a variable or a field; most arguments do
        // not and leave every state as it is. Lambda bodies run later.
        bool stores(ast::ASTNode* node);

        // The state that evaluating `node` in `before` leaves, if known.
        [[nodiscard]] const NullFlowState* after(const ast::ASTNode* node, const NullFlowState& before) const;
        void keep(const ast::ASTNode* node, NullFlowState before, NullFlowState after);

        void clear();

    private:
        std::unordered_map<const ast::ASTNode*, bool> storing;
        // Few states per node: one, and one more for each branch around it.
        std::unordered_map<const ast::ASTNode*, std::vector<std::pair<NullFlowState, NullFlowState>>> states;
    };
}
