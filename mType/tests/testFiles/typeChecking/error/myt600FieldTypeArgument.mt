// MYT-600: writes to fields are type-checked; they had no check at all. Generic arguments are invariant here too.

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

class Holder {
    public Bx<Num> b;
    public constructor() {}
}

Holder h = new Holder();
h.b = new Bx<Tag>(new Tag());
print("unreachable");
