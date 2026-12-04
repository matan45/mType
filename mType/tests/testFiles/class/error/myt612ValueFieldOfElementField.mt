// MYT-612: a field of a value-class field of a value-class array element
// cannot be assigned in place: copy the element to a variable, change it
// there and store it back.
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
