// MYT-595 guard: a class implementing a child interface with a concrete type
// argument provides the whole closure. Lst<E> extends Coll<E>, and IntLst
// implements Lst<Int>, so Coll's get(int): T is required as get(int): Int
// (T -> E -> Int). This compiled before MYT-595 too; now it is actually checked.

import * from "../../lib/primitives/Int.mt";

interface Coll<T> {
    function size(): int;
    function get(int index): T;
}

interface Lst<E> extends Coll<E> {
    function last(): E;
}

class IntLst implements Lst<Int> {
    private Int a;
    private Int b;
    public constructor(Int a, Int b) {
        this.a = a;
        this.b = b;
    }
    public function size(): int { return 2; }
    public function get(int index): Int {
        if (index == 0) {
            return this.a;
        }
        return this.b;
    }
    public function last(): Int { return this.b; }
}

Lst<Int> l = new IntLst(new Int(3), new Int(8));
print(l.size());
Int g = l.get(0);
print(g.getValue());
Int z = l.last();
print(z.getValue());

// Expected output:
// 2
// 3
// 8
