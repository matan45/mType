// MYT-608: a static method or field reached through a subclass binds to the
// class that declares it, at compile time (as in Java). `Sub::keep(x)` used
// to compile and then fail with "Static method not found: Sub::keep"; static
// fields through a subclass read and wrote a non-existent `Sub::COUNT`. A
// subclass's own static still hides the parent's (`Sub::name()`).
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
    public static int COUNT = 3;
    public static function <T> keep(T x): Bx<T> { return new Bx<T>(x); }
    public static function twice(int k): int { return k * 2; }
    public static function name(): string { return "Base"; }
}

class Sub extends Base {
    public constructor() {}
    public static function name(): string { return "Sub"; }
}

class Leaf extends Sub {
    public constructor() {}
}

print(Sub::keep(new Num(5)).value.v);
print(Leaf::keep(new Num(6)).value.v);
int t = Leaf::twice(5);
print(t);
print(Sub::name());
print(Leaf::name());
print(Base::name());
print(Sub::keep<Num>(new Num(7)).value.v);
print(Sub::COUNT);
Sub::COUNT = 4;
print(Base::COUNT);
Leaf::COUNT++;
print(Base::COUNT);
int s = 0;
for (int i = 0; i < 200; i = i + 1) {
    s = s + Sub::twice(i);
}
print(s);

// Expected output:
// 5
// 6
// 10
// Sub
// Sub
// Base
// 7
// 3
// 4
// 5
// 39800
