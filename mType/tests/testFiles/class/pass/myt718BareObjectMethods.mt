// MYT-718: toString(), hashCode() and equals(o) without `this.`, declared by
// the class, inherited from a user class, or Object's own.
function toString(): string { return "free"; }

class Plain {
    public int id;
    public constructor(int id) { this.id = id; }
    public function sameText(): bool { return toString() == this.toString(); }
    public function sameHash(): bool { return hashCode() == this.hashCode(); }
    public function isIt(Plain other): bool { return equals(other); }
}

class Point {
    protected int x;
    public constructor(int x) { this.x = x; }
    public function toString(): string { return "Point " + x; }
    public function text(): string { return "<" + toString() + ">"; }
}

class Dot extends Point {
    public constructor() : super(7) {}
    public function dotText(): string { return "[" + toString() + "]"; }
}

value class Cell {
    public int x;
    public constructor(int x) { this.x = x; }
    public function isIt(Cell other): bool { return equals(other); }
    public function sameHash(): bool { return hashCode() == this.hashCode(); }
}

Plain plain = new Plain(1);
print(plain.sameText());
print(plain.sameHash());
print(plain.isIt(plain));
print(new Point(3).text());
print(new Dot().dotText());
print(new Cell(4).isIt(new Cell(4)));
print(new Cell(4).isIt(new Cell(5)));
print(new Cell(4).sameHash());
print(toString());
