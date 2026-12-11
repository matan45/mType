// MYT-599 guard: allowing `new Bx<int[]>` (an array of a primitive) must not
// let a bare primitive type argument through. `int` alone is still rejected.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
}

Bx<Num> b = new Bx<int>(5);
print("unreachable");
