#include "NullFlowOfTry.hpp"
#include "../types/NullAssignmentScan.hpp"
#include "../../../ast/nodes/statements/CatchNode.hpp"

namespace vm::compiler::visitors
{
    using types::NullAssignmentScan;

    NullFlowOfTry::NullFlowOfTry(types::NullNarrowingTracker& tracker, ast::TryNode& node)
        : tracker(tracker), node(node), onException(tracker.state())
    {
        for (const auto& key : tracker.resolveAll(NullAssignmentScan::keysAssignedIn({node.getTryBlock()})))
        {
            onException.forget(key);
        }
        if (node.getFinallyBlock())
        {
            assignedInFinally = tracker.resolveAll(NullAssignmentScan::keysAssignedIn({node.getFinallyBlock()}));
            tracker.enterJump(types::NullNarrowingTracker::Jump::Kind::Finally, assignedInFinally);
        }
    }

    void NullFlowOfTry::enterCatch()
    {
        ends.join(tracker.state());
        tracker.setState(onException);
    }

    void NullFlowOfTry::enterFinally()
    {
        ends.join(tracker.state());
        tracker.exitJump();
        tracker.setState(onException);
        for (const auto& clause : node.getCatchBlocks())
        {
            tracker.invalidate(NullAssignmentScan::keysAssignedIn({clause->getBody()}));
        }
        inFinally = true;
    }

    void NullFlowOfTry::finish()
    {
        if (!inFinally)
        {
            ends.join(tracker.state());
            tracker.setState(ends);
            return;
        }
        for (const auto& key : assignedInFinally)
        {
            ends.forget(key);
        }
        for (const auto& [key, origin] : tracker.state().facts())
        {
            ends.add(key, origin);
        }
        ends.requireReachable(tracker.state());
        tracker.setState(ends);
    }
}
