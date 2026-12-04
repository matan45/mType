// MYT-612: `p.x = v` on a value-class variable changes that variable (C#'s
// rule for a struct): the changed copy is written back where the value object
// came from. Other copies of it keep their value. The copy used to be dropped,
// so these stores did nothing in either tier, and `int y = (p.x = 5)` stored
// the P object into y.
value class P {
    public int x;
    public constructor(int x) { this.x = x; }
}

value class Pair {
    public P a;
    public P b;
    public constructor(P a, P b) { this.a = a; this.b = b; }
}

class Holder {
    public P p;
    public static P shared = new P(0);
    public constructor() { this.p = new P(1); }
    public function bumpOwn(): int {
        p.x = p.x + 10;
        this.p.x++;
        return p.x;
    }
}

interface Reader { function read(): int; }

P global = new P(1);

function local(int v): int {
    P p = new P(1);
    P copy = p;
    p.x = v;
    p.x += 2;
    p.x++;
    int y = (p.x = p.x * 10);
    return copy.x * 10000 + y;
}

function chain(): int {
    Pair pair = new Pair(new P(1), new P(2));
    pair.b.x = 20;
    return pair.a.x * 100 + pair.b.x;
}

function captured(): int {
    P p = new P(1);
    Reader set = () -> { p.x = 7; return 0; };
    set.read();
    return p.x;
}

global.x = 6;
print("global " + global.x);
Holder h = new Holder();
h.p.x = 3;
print("field " + h.p.x);
print("own field " + h.bumpOwn());
Holder::shared.x = 8;
print("static " + Holder::shared.x);
P[] ps = new P[1];
ps[0] = new P(1);
int fromArray = (ps[0].x = 9);
print("array " + ps[0].x + " " + fromArray);
print("chain " + chain());
print("captured " + captured());

int last = 0;
for (int i = 0; i < 3000; i = i + 1) {
    last = local(i % 5);
}
print("local " + last);

// Expected output:
// global 6
// field 3
// own field 14
// static 8
// array 9 9
// chain 120
// captured 7
// local 10070
