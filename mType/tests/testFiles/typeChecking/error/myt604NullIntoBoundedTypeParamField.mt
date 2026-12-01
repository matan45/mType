// MYT-604 (1): a bare type-parameter field accepts null only when the
// parameter may be instantiated nullable (MYT-280). `T extends Num` cannot.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T extends Num> {
    public T v;
    public constructor(T v) { this.v = v; }
    public function clear(): void { this.v = null; }
}

Bx<Num> b = new Bx<Num>(new Num(1));
b.clear();
