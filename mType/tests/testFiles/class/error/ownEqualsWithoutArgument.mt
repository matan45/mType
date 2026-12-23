// The class has two overloads, equals(Point) and Object's equals(Object).
class Point {
    public int x;
    constructor(int x) { this.x = x; }
    public function equals(Point other): bool { return this.x == other.x; }
    public function hashCode(): int { return this.x; }
}

function never(Point p): bool { return p.equals(); }
