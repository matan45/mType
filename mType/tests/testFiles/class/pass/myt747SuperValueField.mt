// MYT-747: a field of a value object in a field of the parent, through super.
value class V {
    public int x;
    public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
    public function bump(int n): int { this.x = this.x + n; return this.x * 100 + this.y; }
    public function sum(int n): int { return this.x * 100 + this.y; }
    public function toS(): string { return "(" + this.x + "," + this.y + ")"; }
}

class P {
    public V v = new V(1, 0);
    protected V[] list = [new V(1, 1)];
    public constructor() { }
}
class K extends P {
    public constructor() : super() { }
    public function go(): string {
        super.v.x = 3;
        string r = v.toS();
        super.v.x += 3;
        super.v.y++;
        r += v.toS() + super.v.x++ + (++super.v.x) + v.toS();
        super.v.x = (super.v.y = 8);
        r += v.toS() + super.v.bump(1) + v.toS();
        super.v.bump(super.v.y = 5);
        super.list[0].bump(2);
        return r + v.toS() + super.v.sum(super.v.y = 6) + super.list[0].toS();
    }
}
// The parent's field, not the one the child declares again.
class Twice extends P {
    public V v = new V(50, 50);
    public constructor() : super() { }
    public function go(): string { super.v.x = 3; super.v.bump(1); return this.v.toS() + super.v.toS(); }
}
for (int i = 0; i < 300; i++) {
    string a = new K().go();
    string b = new Twice().go();
    if (i % 299 == 0) { print(a); print(b); }
}
