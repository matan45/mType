value class Point { public int n; public constructor(int n) { this.n = n; } }
class Work<T extends Point> {
    public constructor() {}
    public function change(T p): int { p.n = "text"; return p.n; }
}
print(new Work<Point>().change(new Point(1)));
