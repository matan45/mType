// MYT-600: generic type arguments are invariant in every position:
// the result of `m.wrapAll<Num>(a)` is a Bx<Num[]> (method type parameters
// are substituted inside generic arguments too), so it is not a Bx<Tag>.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
    public function put(T v): void { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Wrapper {
    public constructor() {}
    public function <U> wrapAll(U[] items): Bx<U[]> { return new Bx<U[]>(items); }
}

Wrapper m = new Wrapper();
Num[] a = new Num[1];
Bx<Tag> w = m.wrapAll<Num>(a);
print("unreachable");
