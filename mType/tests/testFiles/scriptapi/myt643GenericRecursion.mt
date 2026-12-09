// MYT-643: a recursion whose every level is a reflective call (Method.invoke,
// so VirtualMachine::invokeMethod) made from a generic method. The generic
// method's frame holds its type arguments (CallFrame::typeArgBindings), which
// live in a per-thread pool; a copy of a frame takes a slot of its own. Each
// native call into the VM used to copy the whole call stack, so a recursion D
// levels deep held about D*D/2 copies of those frames at once. Driven from C++
// by ScriptApiNativeTestSuite_NestedUnwind.cpp; no top-level code.

import * from "../lib/reflect/Class.mt";
import * from "../lib/primitives/Int.mt";

class GenericLevel {
    public constructor() { }

    public function down(Int level, Int limit): Int {
        return this.through<Int>(level, level, limit);
    }

    // `isClassOf T` reads the frame's type arguments, so they stay bound.
    public function <T> through(Object probe, Int level, Int limit): Int {
        if (!(probe isClassOf T)) {
            return new Int(-1);
        }
        if (level.getValue() >= limit.getValue()) {
            return level;
        }
        Object[] args = new Object[2];
        args[0] = new Int(level.getValue() + 1);
        args[1] = limit;
        Method next = Class::forName("GenericLevel").getMethod("down", 2);
        return (Int) next.invoke(this, args);
    }
}

// The level the recursion reached (`limit`, or -1 if a type test failed).
function genericDown(int limit): int {
    Int reached = new GenericLevel().down(new Int(1), new Int(limit));
    return reached.getValue();
}
