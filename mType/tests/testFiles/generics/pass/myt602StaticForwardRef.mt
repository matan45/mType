// MYT-602 (3): a generic static called before its class is declared in the
// file is inferred too (ClassRegistrar pre-registers generic statics now).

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

function useIt(): int {
    Bx<Num> b = S::keep(new Num(4));
    return b.value.v;
}

class S {
    public static function <T> keep(T x): Bx<T> { return new Bx<T>(x); }
}

print(useIt());

// Expected output:
// 4
