// MYT-603 (1): field reads had the same gap as method returns: `b.value` on
// a Bx<Num> was untyped, so assigning it to a Tag compiled.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Bx<T> {
    public T value;
    public constructor(T value) { this.value = value; }
    public function get(): T { return this.value; }
}

Bx<Num> b = new Bx<Num>(new Num(1));
Tag t = b.value;
