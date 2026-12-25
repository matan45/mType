#pragma once
#include <string>
#include <vector>
#include "../types/NullNarrowingTracker.hpp"
#include "../../../ast/nodes/statements/TryNode.hpp"

namespace vm::compiler::visitors
{
    /**
     * MYT-749: what is known about null in the parts of a `try` statement. An
     * exception can come from anywhere in the block, so a catch clause starts
     * with what was known before the block and the block does not assign; a
     * finally block likewise, also for the catch clauses. After the statement
     * holds what every part that completes ends with and the finally block
     * leaves alone, and what the finally block finds out.
     */
    class NullFlowOfTry
    {
    public:
        NullFlowOfTry(types::NullNarrowingTracker& tracker, ast::TryNode& node);

        void enterCatch();
        void enterFinally();
        void finish();

    private:
        types::NullNarrowingTracker& tracker;
        ast::TryNode& node;
        types::NullFlowState onException;
        types::NullFlowState ends = types::NullFlowState::unreachable();
        std::vector<std::string> assignedInFinally;
        bool inFinally = false;
    };
}
