// MYT-539: reflective invoke of an instance method, from a shallow frame and
// from 64 frames deep. Medians are recorded in docs/bench-baseline.md.
// TARGET: ~1-5s JIT-on and --no-jit.
// Path: Method.invoke -> __reflect_invokeMethod -> VirtualMachine::invokeMethod,
// one nested interpreter loop per call. The same loop runs in invokeShallow
// (about 3 frames deep) and in invokeDeep (reached through descend, 64 frames
// deeper), interleaved over 5 rounds so warm-up does not favour either half.
// Before MYT-643 every call copied the whole call stack, so the deep half cost
// more; with the depth-only restore both halves should cost the same. Run with
// --profile=full to see the two halves separately.

import * from "../lib/reflect/Class.mt";
import * from "../lib/reflect/Method.mt";

class Arg {
    public int v;

    public constructor(int v) {
        this.v = v;
    }
}

class InvokeTarget {
    public int sum;

    public constructor() {
        this.sum = 0;
    }

    public function add(Arg a): void {
        this.sum = this.sum + a.v;
    }
}

// Static methods, not top-level functions: a top-level function that calls a
// void top-level function crashes once the JIT compiles it (found while
// writing this benchmark; reproduced on every build since 2026-12-04).
class Driver {
    public static function invokeShallow(Method m, InvokeTarget target, Object[] args, int n): void {
        for (int i = 0; i < n; i = i + 1) {
            m.invoke(target, args);
        }
    }

    public static function invokeDeep(Method m, InvokeTarget target, Object[] args, int n): void {
        for (int i = 0; i < n; i = i + 1) {
            m.invoke(target, args);
        }
    }

    public static function descend(int depth, Method m, InvokeTarget target, Object[] args, int n): void {
        if (depth <= 0) {
            Driver::invokeDeep(m, target, args, n);
            return;
        }
        Driver::descend(depth - 1, m, target, args, n);
    }
}

int DEPTH = 64;
int ROUNDS = 5;
int PER_ROUND = 120000;

Method add = Class::forName("InvokeTarget").getMethod("add", 1);
Object[] args = new Object[1];
args[0] = new Arg(3);
InvokeTarget shallow = new InvokeTarget();
InvokeTarget deep = new InvokeTarget();

for (int r = 0; r < ROUNDS; r = r + 1) {
    Driver::invokeShallow(add, shallow, args, PER_ROUND);
    Driver::descend(DEPTH, add, deep, args, PER_ROUND);
}

print("reflection_invoke_hot shallow=" + shallow.sum + " deep=" + deep.sum + " depth=" + DEPTH);
