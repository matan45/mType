// MYT-649: a value of a type parameter stored into a string field (type-parameter
// values were not checked for any field).
class Box<T> {
    public string s;
    private T v;
    public constructor(T v) { this.v = v; this.s = "x"; }
    public function copy(): void { this.s = this.v; }
}

class Foo {
    public constructor() {}
}

Box<Foo> b = new Box<Foo>(new Foo());
b.copy();
print(b.s);

// Expected error: Type mismatch: cannot assign object to string
