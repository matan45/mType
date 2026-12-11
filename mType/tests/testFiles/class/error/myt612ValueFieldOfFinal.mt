// MYT-612: changing a field of a value object replaces the whole object, so a
// final variable holding one cannot have its fields assigned.
value class P {
    public int x;
    public constructor(int x) { this.x = x; }
}

function go(): int {
    final P p = new P(1);
    p.x = 5;
    return p.x;
}

print(go());
