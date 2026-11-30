// MYT-599: an opening `[` inside generic type arguments must be closed
// immediately by `]`. The generic-argument parser used to skip both silently.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
}

Num[] a = new Num[1];
Bx<Num[]> b = new Bx<Num[>(a);
print("unreachable");
