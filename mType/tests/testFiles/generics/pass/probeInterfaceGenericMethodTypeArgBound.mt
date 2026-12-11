// MYT-565 probe 8f, flipped by MYT-597: a generic method called through an
// INTERFACE receiver gets its method type parameter bound from the caller's
// explicit type argument, as through a class receiver. Inside the callee,
// `isClassOf R` prints true for both calls; through the interface it threw
// "Type parameter 'R' is not bound in this context".
// Design element: StreamImpl.collect<R> reached through the Stream interface
// (MYT-578) may reflect on R (`isClassOf R`, `(R)x`) when the caller names it.
// The binding is by position (MYT-630): an implementation may name its type
// parameter differently (myt630InterfaceRenamedTypeParam.mt).

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

interface Sink<T, R> {
    function put(T item): void;
    function result(): R;
}

class NumSink implements Sink<Num, Num> {
    private int s;
    public constructor() { this.s = 0; }
    public function put(Num item): void { this.s = this.s + item.v; }
    public function result(): Num { return new Num(this.s); }
}

interface Src<T> {
    function <R> drainTo(Sink<T, R> sink): R;
}

class OneSrc<T> implements Src<T> {
    private T x;
    public constructor(T x) { this.x = x; }
    public function <R> drainTo(Sink<T, R> sink): R {
        sink.put(this.x);
        R res = sink.result();
        print(res isClassOf R);
        return res;
    }
}

OneSrc<Num> a = new OneSrc<Num>(new Num(7));
Num viaClass = a.drainTo<Num>(new NumSink());
Src<Num> s = a;
Num viaInterface = s.drainTo<Num>(new NumSink());
print(viaInterface.v);

// Expected output:
// true
// true
// 7
