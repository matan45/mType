// MYT-539: reflective construction. Medians are recorded in
// docs/bench-baseline.md. TARGET: ~1-5s JIT-on and --no-jit.
// Path (MYT-551): Constructor.newInstance -> __reflect_constructorNewInstance ->
// InvocationBinder -> VirtualMachine::constructWith. Made's constructor computes its field, so the
// trivial-constructor shortcut (fields copied without a frame) is not taken
// and every call runs the constructor in a nested interpreter loop. One Made
// is allocated per call, so the time includes collecting short-lived objects.

import * from "../lib/reflect/Class.mt";
import * from "../lib/reflect/Constructor.mt";

class Seed {
    public int v;

    public constructor(int v) {
        this.v = v;
    }
}

class Made {
    public int v;

    public constructor(Seed s) {
        this.v = s.v * 2 + 1;
    }
}

Seed[] seeds = new Seed[8];
for (int i = 0; i < 8; i = i + 1) {
    seeds[i] = new Seed(i + 1);
}

Constructor ctor = Class::forName("Made").getConstructor(1);
Object[] args = new Object[1];

int N = 800000;
int total = 0;
for (int i = 0; i < N; i = i + 1) {
    args[0] = seeds[i % 8];
    Made made = (Made) ctor.newInstance(args);
    total = total + made.v;
}

print("reflection_newinstance_hot total=" + total);
