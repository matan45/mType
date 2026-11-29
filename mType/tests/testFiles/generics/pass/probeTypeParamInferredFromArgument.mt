// MYT-565 probe 8 (WORKS WITH LIMITS): the same `drainTo(Sink<T, R>): R` call
// through the interface-typed receiver WITHOUT an explicit type argument:
// `s.drainTo(...)`. It compiles and runs, but by erasure, not inference: on
// interface receivers R is never inferred or bound, and the result's static
// type is unknown, so assigning it to Bag<Int> is accepted unchecked.
// On a CLASS receiver the same call is rejected
// (generics/error/probeTypeParamInferredClassReceiver.mt).
// Design element: whether `s.collect(Collectors::toList<Int>())` needs
// `collect<List<Int>>` (MYT-578 AC7).

import * from "../../lib/primitives/Int.mt";

interface Sink<T, R> {
    function put(T item): void;
    function result(): R;
}

interface Src<T> {
    function <R> drainTo(Sink<T, R> sink): R;
}

class ArraySrc<T> implements Src<T> {
    private T[] data;
    private int n;
    public constructor() {
        this.data = new T[4];
        this.n = 0;
    }
    public function push(T item): void {
        this.data[this.n] = item;
        this.n = this.n + 1;
    }
    public function <R> drainTo(Sink<T, R> sink): R {
        for (int i = 0; i < this.n; i++) {
            sink.put(this.data[i]);
        }
        return sink.result();
    }
}

class Bag<E> {
    private int count;
    public constructor(int count) { this.count = count; }
    public function getCount(): int { return this.count; }
}

class BagSink implements Sink<Int, Bag<Int>> {
    private int seen;
    public constructor() { this.seen = 0; }
    public function put(Int item): void { this.seen = this.seen + item.getValue(); }
    public function result(): Bag<Int> { return new Bag<Int>(this.seen); }
}

ArraySrc<Int> a = new ArraySrc<Int>();
a.push(new Int(3));
a.push(new Int(4));
Src<Int> s = a;
Bag<Int> b = s.drainTo(new BagSink());
print(b.getCount());

// Expected output:
// 7
