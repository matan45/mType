// MYT-612: assigning a field of a value-class loop variable replaces its value
// object, so it counts as assigning the variable: after a lambda captured it,
// that is rejected (each iteration's lambda keeps its own copy).
value class P {
    public int x;
    public constructor(int x) { this.x = x; }
}

interface Reader { function read(): int; }

function go(): int {
    Reader[] rs = new Reader[2];
    for (int i = 0; i < 2; i = i + 1) {
        P p = new P(i);
        rs[i] = () -> p.x;
        p.x = 9;
    }
    return rs[0].read();
}

print(go());
