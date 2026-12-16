// MYT-642 — recursions whose every level is a call from native code back into
// the VM: each one runs a nested interpreter loop on the native stack, so the
// native stack (not the VM's frame limit) bounds them. Driven from C++ by
// ScriptApiNativeTestSuite_NativeStack.cpp; no top-level code.

import * from "../lib/reflect/Class.mt";
import * from "../lib/primitives/Int.mt";
import * from "../lib/exceptions/Exception.mt";

// The deepest level the current recursion reached.
class Probe {
    public static int deepest = 0;

    public static function reach(int level): void {
        if (level > Probe::deepest) {
            Probe::deepest = level;
        }
    }
}

// Reflection's Method.invoke: VirtualMachine::invokeMethod per level.
class Deep {
    public constructor() { }

    public function down(Int level, Int limit): Int {
        Probe::reach(level.getValue());
        if (level.getValue() >= limit.getValue()) {
            return level;
        }
        Object[] args = new Object[2];
        args[0] = new Int(level.getValue() + 1);
        args[1] = limit;
        Method self = Class::forName("Deep").getMethod("down", 2);
        return (Int) self.invoke(this, args);
    }

    public function downThenThrow(Int level, Int limit): Int {
        if (level.getValue() >= limit.getValue()) {
            throw new Exception("bottom reached");
        }
        Object[] args = new Object[2];
        args[0] = new Int(level.getValue() + 1);
        args[1] = limit;
        Method self = Class::forName("Deep").getMethod("downThenThrow", 2);
        return (Int) self.invoke(this, args);
    }
}

// Reflection's Constructor.newInstance: VirtualMachine::createObject per level.
class Tower {
    public Object? above;

    public constructor(Int level, Int limit) {
        Probe::reach(level.getValue());
        if (level.getValue() < limit.getValue()) {
            Object[] args = new Object[2];
            args[0] = new Int(level.getValue() + 1);
            args[1] = limit;
            this.above = Class::forName("Tower").getConstructor(2).newInstance(args);
        }
    }
}

// toString() run by a string concatenation: the VM's mini-interpreter per level.
class Chain {
    public int level;
    public int limit;
    public bool throwAtBottom;

    public constructor(int level, int limit, bool throwAtBottom) {
        this.level = level;
        this.limit = limit;
        this.throwAtBottom = throwAtBottom;
    }

    public function toString(): string {
        Probe::reach(this.level);
        if (this.level >= this.limit) {
            if (this.throwAtBottom) {
                throw new Exception("bottom reached");
            }
            return "end";
        }
        return "" + new Chain(this.level + 1, this.limit, this.throwAtBottom);
    }
}

function deepestReached(): int {
    return Probe::deepest;
}

// Each returns the deepest level its recursion reached.
function reflectDown(int limit): int {
    Probe::deepest = 0;
    Int bottom = new Deep().down(new Int(1), new Int(limit));
    return bottom.getValue();
}

function constructDown(int limit): int {
    Probe::deepest = 0;
    Tower tower = new Tower(new Int(1), new Int(limit));
    return Probe::deepest;
}

function toStringDown(int limit): int {
    Probe::deepest = 0;
    string text = "" + new Chain(1, limit, false);
    return Probe::deepest;
}

// The message of the exception at the end of `e`'s cause chain (MYT-552:
// each reflective level wraps what the level below threw).
function rootMessage(Exception e): string {
    Exception current = e;
    for (int guard = 0; guard < 1000000; guard = guard + 1) {
        Exception? cause = current.getCause();
        if (cause == null) {
            return current.getMessage();
        }
        current = cause;
    }
    return current.getMessage();
}

// Each throws at the bottom of its recursion and catches at the top.
function reflectThrow(int limit): string {
    try {
        Int never = new Deep().downThenThrow(new Int(1), new Int(limit));
        return "not thrown";
    } catch (Exception e) {
        return rootMessage(e);
    }
}

function toStringThrow(int limit): string {
    try {
        string never = "" + new Chain(1, limit, true);
        return "not thrown";
    } catch (Exception e) {
        return e.getMessage();
    }
}
