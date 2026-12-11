// MYT-603 (2): with explicit method type arguments, the receiver's class
// parameters stayed unsubstituted in the expected parameter types, so the
// `T x` parameter of `put2<Tag>` on a `Bx<Num>` accepted a Tag.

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

    public function <U> put2(T x, U tag): int {
        return 1;
    }
}

Bx<Num> b = new Bx<Num>(new Num(1));
print(b.put2<Tag>(new Tag(), new Tag()));
