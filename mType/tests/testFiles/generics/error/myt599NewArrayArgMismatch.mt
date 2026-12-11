// MYT-599: a declaration whose `new` names different type arguments is
// rejected. Before the fix this failed only by accident: the parser dropped
// the `[]`, and the constructor check then reported "expects Apple but got
// Apple[]".

class Apple {
    public constructor() {}
}

class Pear {
    public constructor() {}
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
}

Apple[] a = new Apple[1];
Bx<Pear[]> b = new Bx<Apple[]>(a);
print("unreachable");
