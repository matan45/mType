// MYT-581: a generic interface's overloads are substituted per overload. A
// generic class implements both with its own type parameter name.

import * from "../../lib/primitives/Int.mt";

interface Pair<T> {
    function pick(): T;
    function pick(bool second): T;
}

class Two<E> implements Pair<E> {
    private E first;
    private E other;
    public constructor(E first, E other) { this.first = first; this.other = other; }
    public function pick(bool second): E {
        if (second) {
            return this.other;
        }
        return this.first;
    }
    public function pick(): E { return this.first; }
}

Pair<Int> p = new Two<Int>(new Int(7), new Int(8));
Int a = p.pick();
Int b = p.pick(true);
print(a.getValue());
print(b.getValue());
print(p.pick(false).getValue() + p.pick(true).getValue());

// Expected output:
// 7
// 8
// 15
