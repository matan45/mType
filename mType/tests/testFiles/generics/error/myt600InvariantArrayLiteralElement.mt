// MYT-600: generic type arguments are invariant in every position:
// an element of an array literal (the literal is retyped to the declared array
// type only when every element fits).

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

Bx<Num>[] boxes = [new Bx<Tag>(new Tag())];
print("unreachable");
