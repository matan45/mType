// MYT-600: generic type arguments are invariant in every position:
// reassignment. Before MYT-600 only `T<..> x = new T<..>(..)` compared type
// arguments; this reassignment compiled.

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

class Apple {
    public constructor() {}
}

class Pear {
    public constructor() {}
}

function swap(Bx<Pear[]> b, Bx<Apple[]> other): void {
    b = other;
}

print("unreachable");
