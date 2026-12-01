// MYT-603 (1): a method returning the receiver's type parameter was untyped
// ("") on a parameterized receiver, so `Tag t = b.get()` on a Bx<Num> compiled.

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
Tag t = b.get();
