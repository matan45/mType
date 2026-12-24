#pragma once
#include <algorithm>

namespace vm::jit
{
    // The depth of the operand stack model while code is emitted, and the
    // deepest it has been. An emitter writes the slot at the current depth
    // before it raises the depth, so no code touches a slot past peak().
    class JitOperandDepth
    {
    public:
        operator int() const { return depth; }
        int peak() const { return deepest; }

        JitOperandDepth& operator=(int next)
        {
            depth = next;
            deepest = std::max(deepest, next);
            return *this;
        }
        JitOperandDepth& operator+=(int slots) { return *this = depth + slots; }
        JitOperandDepth& operator-=(int slots) { return *this = depth - slots; }
        void operator++(int) { *this = depth + 1; }
        void operator--(int) { *this = depth - 1; }

    private:
        int depth = 0;
        int deepest = 0;
    };
}
