// MYT-539: reflective invoke of a static method. Medians are recorded in
// docs/bench-baseline.md. TARGET: ~1-5s JIT-on and --no-jit.
// Path: the raw native __reflect_invokeStaticMethod(classHandle, methodHandle,
// int[] args, accessible) -> VirtualMachine::invokeStaticMethod, one nested
// interpreter loop per call. Method.invoke(null, ...) cannot reach static
// methods yet (MYT-550); switch this benchmark to it once it can.

import * from "../lib/reflect/Class.mt";
import * from "../lib/reflect/Method.mt";

class StaticTarget {
    public static function add(int a, int b): int {
        return a + b;
    }
}

Method m = Class::forName("StaticTarget").getMethod("add", 2);
int classHandle = m.getClassHandle();
int methodHandle = m.getNativeHandle();
bool accessible = m.isAccessible();

int[] args = new int[2];
args[1] = 4;

int N = 2400000;
int total = 0;
for (int i = 0; i < N; i = i + 1) {
    args[0] = i % 10;
    int r = __reflect_invokeStaticMethod(classHandle, methodHandle, args, accessible);
    total = total + r;
}

print("reflection_static_invoke_hot total=" + total);
