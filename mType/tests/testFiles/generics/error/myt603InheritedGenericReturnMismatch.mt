// MYT-603 (1): two steps of substitution: Sub<U> extends Bx<Wrap<U>>, so
// get() on a Sub<Num> returns Wrap<Num>.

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

class Wrap<W> {
    public W inner;
    public constructor(W inner) { this.inner = inner; }
}

class Sub<U> extends Bx<Wrap<U>> {
    public constructor(Wrap<U> w) : super(w) {}
}

Sub<Num> s = new Sub<Num>(new Wrap<Num>(new Num(1)));
Wrap<Tag> w = s.get();
