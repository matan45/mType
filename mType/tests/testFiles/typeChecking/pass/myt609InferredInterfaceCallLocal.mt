// MYT-609: the result of a call through an interface has the interface
// method's declared type, so `x = fn.apply(1)` is an int local and widens when
// compared with a float. It was untyped ("GT requires numeric operands"). A
// generic interface still takes its type from the receiver's type arguments.
// The JIT loop adds the call result as an int.
import * from "../../lib/primitives/Int.mt";

interface IntFunction {
    function apply(int x): int;
}

interface Source<T> {
    function get(): T;
}

class IntSource implements Source<Int> {
    public constructor() {}
    public function get(): Int { return new Int(7); }
}

function above(IntFunction fn): bool {
    x = fn.apply(1);
    return x > 0.5;
}

function fromSource(Source<Int> src): int {
    v = src.get();
    return v.getValue() + 1;
}

function sum(IntFunction fn, int n): int {
    int total = 0;
    for (int i = 0; i < n; i = i + 1) {
        total = total + fn.apply(i);
    }
    return total;
}

IntFunction twice = y -> y * 2;
print(above(twice));
print(fromSource(new IntSource()));
print(sum(twice, 3000));

// Expected output:
// true
// 8
// 8997000
