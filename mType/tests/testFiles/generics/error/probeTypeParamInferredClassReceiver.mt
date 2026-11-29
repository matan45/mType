// MYT-565 probe 8c (tripwire, accepted limit): the same `drainTo(Sink<T, R>): R`
// call without an explicit type argument, but through the CLASS-typed
// receiver (ArraySrc<Int>). Method type-argument inference is not supported
// for method calls ("Phase 1"), so the call is rejected. Through the
// interface receiver it compiles (probeTypeParamInferredFromArgument.mt).
// Design element: calls on StreamImpl or a concrete collection must spell
// `collect<R>` explicitly (MYT-578 AC7).
// Tripwire: flips when method type-argument inference lands.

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
Bag<Int> b = a.drainTo(new BagSink());
print(b.getCount());

// Expected error: Generic method 'drainTo' requires explicit type arguments
