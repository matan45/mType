// MYT-581 AC2: a lambda argument takes its parameter types from the overload
// chosen by argument count (`x` is Int in the 1-arity form; `x, y` are Int in
// the 2-arity form, so `getValue()` resolves on them).

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/functional/BinaryOperator.mt";

interface Combiner<T> {
    function combine(Function<T, T> f): T;
    function combine(T seed, BinaryOperator<T> op): T;
}

class IntPair implements Combiner<Int> {
    private Int a;
    private Int b;
    public constructor(Int a, Int b) { this.a = a; this.b = b; }
    public function combine(Function<Int, Int> f): Int {
        return new Int(f.apply(this.a).getValue() + f.apply(this.b).getValue());
    }
    public function combine(Int seed, BinaryOperator<Int> op): Int {
        return op.apply(op.apply(seed, this.a), this.b);
    }
}

Combiner<Int> c = new IntPair(new Int(3), new Int(4));
print(c.combine(x -> new Int(x.getValue() * 10)).getValue());
print(c.combine(new Int(100), (x, y) -> new Int(x.getValue() - y.getValue())).getValue());

// Expected output:
// 70
// 93
