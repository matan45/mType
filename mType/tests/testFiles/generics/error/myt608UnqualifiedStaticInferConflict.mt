// MYT-608: an unqualified generic static call inside a class infers its type
// argument from the arguments, so the conflict with the declared type is
// reported (it used to leave T unbound and accept the assignment).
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

class S {
    public static function <T> keep(T x): Bx<T> { return new Bx<T>(x); }
    public static function run(): void {
        Bx<Tag> b = keep(new Num(1));
        print(b == null);
    }
}

S::run();
