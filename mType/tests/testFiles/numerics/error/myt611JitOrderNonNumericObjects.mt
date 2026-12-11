// MYT-611: `<` on two values that are not numbers fails in JIT-compiled code
// with the interpreter's error. `less` is compiled after 300 calls with Int
// boxes (which compare by value) and then called with two plain objects.
import * from "../../lib/primitives/Int.mt";

class Node {
    public constructor() {}
}

function less(Object a, Object b): bool {
    return a < b;
}

int lows = 0;
for (int i = 0; i < 300; i = i + 1) {
    if (less(new Int(i), new Int(300))) { lows = lows + 1; }
}
print(lows);
print(less(new Node(), new Node()));
