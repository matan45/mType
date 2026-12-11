// MYT-600: a `Bx<T>[]` parameter does not match a single `Bx<Num>` argument.
// Inference read the arguments between the first '<' and the last '>' and
// bound T = Num, ignoring the missing array dimension.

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

function <T> firstBoxed(Bx<T>[] bs): T {
    return bs[0].get();
}

Bx<Num> b = new Bx<Num>(new Num(1));
firstBoxed(b);
