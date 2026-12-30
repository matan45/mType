// MYT-612, MYT-747: a field of a value-class field of a value-class array
// element. The element is replaced in the array; it was a compile error.
value class P {
    public int x;
    public constructor(int x) { this.x = x; }
}

value class Pair {
    public P a;
    public constructor(P a) { this.a = a; }
}

Pair[] pairs = new Pair[1];
pairs[0] = new Pair(new P(1));
pairs[0].a.x = 5;
print(pairs[0].a.x);
