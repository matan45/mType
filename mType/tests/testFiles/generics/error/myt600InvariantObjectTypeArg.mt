// MYT-600: generic type arguments are invariant in every position:
// `Bx<Object>` is not a wildcard; a `Bx<Num>` argument does not fit it.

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

function describe(Bx<Object> b): int {
    return 1;
}

print(describe(new Bx<Num>(new Num(1))));
