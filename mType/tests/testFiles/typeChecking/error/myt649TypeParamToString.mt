// MYT-649: a value of a type parameter is not a string.
class Box<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function asText(): string {
        string s = this.v;
        return s;
    }
}

class Foo {
    public constructor() {}
}

Box<Foo> b = new Box<Foo>(new Foo());
print(b.asText());

// Expected error: Type mismatch: cannot assign object to string
