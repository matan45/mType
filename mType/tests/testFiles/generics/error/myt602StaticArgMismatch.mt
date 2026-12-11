// MYT-602 (3): static method arguments were never type-checked: `S::f(x)`
// skipped validation ("those validate via the method path", which never ran).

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
    public static function f(Num n): int { return n.v; }
}

print(S::f(new Tag()));
