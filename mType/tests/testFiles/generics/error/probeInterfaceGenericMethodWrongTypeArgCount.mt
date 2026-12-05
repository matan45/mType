// MYT-565 probe 8e, flipped by MYT-597: on an INTERFACE receiver, explicit
// method type arguments are checked against the interface signature, as a
// class receiver checks them. `drainTo` declares one type parameter, so
// `s.drainTo<Int, Int>(...)` is a compile error. It compiled and ran: the
// type arguments were neither counted nor bound.
// Design element: `collect<R>` called through the Stream interface (MYT-578).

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
Bag<Int> b = s.drainTo<Int, Int>(new BagSink());
print(b.getCount());

// Expected error: Method 'drainTo' expects 1 type argument(s), but got 2
