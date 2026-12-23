// MYT-604 (1): a literal null may be stored into a field declared `?`
// (through obj.f, this.f, an unqualified write and an initializer), and into
// a bare type-parameter field whose parameter is unbounded (MYT-280: T may
// be instantiated with a nullable type), also through a receiver that does
// so (MYT-735: a Box<Num> takes no null).

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Holder {
    public Num? n;
    public Num? spare = null;
    public constructor() { this.n = null; }
    public function reset(): void {
        n = null;
        this.spare = null;
    }
}

class Box<T> {
    public T v;
    public constructor(T v) { this.v = v; }
    public function clear(): void { this.v = null; }
}

Holder h = new Holder();
h.n = new Num(1);
h.n = null;
h.reset();
Box<Num?> b = new Box<Num?>(new Num(2));
b.v = null;
b.clear();
print(h.n == null);
print(h.spare == null);
print("ok");

// Expected output:
// true
// true
// ok
