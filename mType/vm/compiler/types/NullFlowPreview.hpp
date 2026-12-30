#pragma once
#include <optional>
#include <string>
#include <vector>
#include "NullFlowState.hpp"
#include "TypeInferenceEngine.hpp"

namespace ast { class ASTNode; }

namespace vm::compiler::types
{
    class NullNarrowingTracker;
    struct NullConditionFacts;

    /**
     * MYT-749: what is known about null after expressions that have not been
     * compiled yet. The arguments of a call are checked, and its overload is
     * chosen, before the first of them is compiled, but the second one runs
     * after the first: `f(k = null, k)`. The state before is back at the end.
     */
    class NullFlowPreview
    {
    public:
        // Without a tracker nothing is known and nothing is done.
        NullFlowPreview(NullNarrowingTracker* tracker, const TypeInferenceEngine& inference);
        ~NullFlowPreview();
        NullFlowPreview(const NullFlowPreview&) = delete;
        NullFlowPreview& operator=(const NullFlowPreview&) = delete;

        // Moves the state past `node`.
        void evaluate(ast::ASTNode* node);
        // The branch taken when `condition` is true (or false): evaluates it
        // and adds what it says about null.
        void enterBranch(ast::ASTNode* condition, bool holds);
        // The same for a condition evaluated already.
        void assume(const NullConditionFacts& facts, bool holds);
        // What `key` names is not null from here on.
        void narrow(const std::string& key);
        // Goes back to the state before, without what is known about `assigned`.
        void restart(const std::vector<std::string>& assigned);

    private:
        void evaluateParts(ast::ASTNode* node);
        // `a && b`, `c ? a : b`, `a?.m(b)`: a part that may be skipped.
        static bool mayRunInPart(ast::ASTNode* node);
        // What is inferred from here on belongs to the state now reached.
        void stateChanged();

        NullNarrowingTracker* tracker;
        const TypeInferenceEngine& inference;
        NullFlowState before;
        std::optional<TypeInferenceEngine::SeparateInferenceScope> inferences;
    };
}
