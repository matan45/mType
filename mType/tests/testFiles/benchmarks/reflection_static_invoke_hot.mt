// MYT-539: reflective invoke of a static method. Medians are recorded in
// docs/bench-baseline.md. TARGET: ~1-5s JIT-on and --no-jit.
// Path (MYT-550): Method.invoke(null, args) -> InvocationBinder (argument
// checks) -> VirtualMachine::invokeResolved, one nested interpreter loop per
// call. Before MYT-550 this used the raw native __reflect_invokeStaticMethod
// (Method.invoke could not reach static methods), so its earlier medians are
// not comparable.

import * from "../lib/primitives/Int.mt";
import * from "../lib/reflect/Class.mt";
import * from "../lib/reflect/Method.mt";

class StaticTarget {
    public static function add(int a, int b): int {
        return a + b;
    }
}

Method m = Class::forName("StaticTarget").getMethod("add", 2);

Object[] args = new Object[2];
args[1] = new Int(4);

int N = 2400000;
int total = 0;
for (int i = 0; i < N; i = i + 1) {
    args[0] = new Int(i % 10);
    int r = (int) m.invoke(null, args);
    total = total + r;
}

print("reflection_static_invoke_hot total=" + total);
