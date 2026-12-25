// MYT-611: `<` on two values that are not numbers fails in JIT-compiled code
// with the interpreter's error. `less` is compiled after 300 calls with Int
// boxes (which compare by value) and then called with two plain objects.
import * from "../../lib/primitives/Int.mt";
import * from "../support/Held.mt";

class Node {
    public constructor() {}
}

function <T> less(T a, T b): bool {
    return keep<T>(a).as(new Same<T>()).get() < keep<T>(b).as(new Same<T>()).get();
}

int lows = 0;
for (int i = 0; i < 300; i = i + 1) {
    if (less(new Int(i), new Int(300))) { lows = lows + 1; }
}
print(lows);
print(less(new Node(), new Node()));
