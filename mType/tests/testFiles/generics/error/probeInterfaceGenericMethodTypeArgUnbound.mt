// MYT-565 probe 8f (tripwire): a generic method called through an INTERFACE
// receiver never gets its method type parameter bound, even when the caller
// passes it explicitly. Inside the callee, `isClassOf R` works for the
// class-receiver call (prints true) but throws at run time for the
// interface-receiver call.
// Design element: StreamImpl.collect<R> reached through the Stream interface
// (MYT-578) must not reflect on R (`isClassOf R`, `(R)x`).
// Tripwire (MYT-597): flips when interface-receiver calls bind method type arguments.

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

// Expected error: Type parameter 'R' is not bound in this context
