// MYT-600: generic type arguments are invariant in every position:
// the value stored into a Promise<Bx<Num>> must be a Bx<Num>.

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

Promise<Bx<Num>> p = new Bx<Tag>(new Tag());
print("unreachable");
