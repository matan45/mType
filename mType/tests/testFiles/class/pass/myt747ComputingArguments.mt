// MYT-747: a value-class method that only computes needs no late read of the
// receiver; one that does anything else, however hidden, still gets it.
value class V {
    public float x;
    public float y;
    public constructor(float x, float y) { this.x = x; this.y = y; }
    public function scale(float f): V { return new V(this.x * f, this.y * f); }
    public function plus(V o): V { float sum = x + o.x; return new V(sum, y + o.y); }
    public function larger(V o): V { if (this.x > o.x) { return this; } return o; }
    public function move(V by): void { this.x = this.x + by.x; this.y = this.y + by.y; }
    public function text(): string { return "(" + this.x + "," + this.y + ")"; }
}

class Body {
    public V pos = new V(1.0, 2.0);
    public V speed = new V(10.0, 20.0);
    public constructor() { }
    public function jump(): int { this.pos = new V(100.0, 200.0); return 1; }
}

// Its text moves the body.
class Loud {
    public Body body;
    public constructor(Body body) { this.body = body; }
    @Override public function toString(): string { this.body.jump(); return "loud"; }
}

value class Sly {
    public float n = 1.0;
    public constructor() { }
    public function byStore(Body b): V { b.pos = new V(50.0, 60.0); return new V(this.n, this.n); }
    public function byCall(Body b): V { b.jump(); return new V(this.n, this.n); }
    public function byText(Loud l): V { string s = "" + l; return new V(this.n, this.n); }
    public function byField(Loud l): string { return l + "!"; }
    public function byStep(int[] a): V { a[0]++; return new V(this.n, this.n); }
}
value class Greedy {
    public float n;
    public constructor(Body b) { b.pos = new V(7.0, 8.0); this.n = 1.0; }
    public constructor(int n) { this.n = n; }
    public function v(): V { return new V(this.n, this.n); }
}
value class Eager {
    public float n = Eager::next();
    public static Body? body = null;
    public constructor() { }
    public static function next(): float { Body? b = Eager::body; if (b != null) { b.pos = new V(9.0, 9.0); } return 1.0; }
    public function v(): V { return new V(this.n, this.n); }
}

class World {
    public Body b = new Body();
    public Sly sly = new Sly();
    public constructor() { }
    public function computing(): string {
        this.b.pos.move(this.b.speed.scale(0.5));
        this.b.pos.move(this.b.speed.plus(this.b.pos).larger(this.b.speed).scale(2.0));
        this.b.pos.move(new V(1.0, 1.0));
        return this.b.pos.text() + this.b.pos.plus(this.b.speed.scale(0.1)).text();
    }
    public function hidden(): string {
        Loud loud = new Loud(this.b);
        int[] a = [0];
        this.b.pos.move(this.sly.byStore(this.b));
        string r = this.b.pos.text();
        this.b.pos.move(this.sly.byCall(this.b));
        r += this.b.pos.text();
        this.b.pos = new V(0.0, 0.0);
        this.b.pos.move(this.sly.byText(loud));
        r += this.b.pos.text();
        this.b.pos = new V(0.0, 0.0);
        this.b.pos.move(new V(this.sly.byField(loud) == "loud!" ? 1.0 : 2.0, 1.0));
        r += this.b.pos.text();
        this.b.pos.move(this.sly.byStep(a));
        this.b.pos.move(new Greedy(this.b).v());
        r += this.b.pos.text() + a[0];
        Eager::body = this.b;
        this.b.pos.move(new Eager().v());
        return r + this.b.pos.text();
    }
}
for (int i = 0; i < 300; i++) {
    World w = new World();
    string r = w.computing() + " " + w.hidden();
    if (i % 299 == 0) { print(r); }
}
