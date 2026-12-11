// MYT-581 AC2: the lambda passed to the 2-arity overload is typed from that
// overload (`x` is Int), so a call to a method Int lacks is a compile error.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/functional/BinaryOperator.mt";

interface Combiner<T> {
    function combine(Function<T, T> f): T;
    function combine(T seed, BinaryOperator<T> op): T;
}

class IntPair implements Combiner<Int> {
    private Int a;
    public constructor(Int a) { this.a = a; }
    public function combine(Function<Int, Int> f): Int { return f.apply(this.a); }
    public function combine(Int seed, BinaryOperator<Int> op): Int { return op.apply(seed, this.a); }
}

Combiner<Int> c = new IntPair(new Int(3));
print(c.combine(new Int(1), (x, y) -> x.noSuchMethod()).getValue());

// Expected error: Instance method 'noSuchMethod' not found in class 'Int'
