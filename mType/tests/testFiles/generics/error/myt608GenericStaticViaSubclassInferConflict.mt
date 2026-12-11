// MYT-608: type-argument inference for an inherited static called through a
// subclass reads the declaring class's metadata, so `Sub::keep(new Num(1))`
// infers T = Num and conflicts with the declared `Bx<Tag>` (it used to find
// no metadata, leave T unbound and skip the check).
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
}

class Base {
    public static function <T> keep(T x): Bx<T> { return new Bx<T>(x); }
}

class Sub extends Base {
    public constructor() {}
}

Bx<Tag> b = Sub::keep(new Num(1));
print(b == null);
