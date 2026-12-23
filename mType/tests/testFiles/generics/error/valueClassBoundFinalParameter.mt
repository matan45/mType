value class Point { public int n; public constructor(int n) { this.n = n; } }
class Work<T extends Point> {
    public constructor() {}
    public function change(T p): int { final T kept = p; kept.n = 2; return kept.n; }
}
print(new Work<Point>().change(new Point(1)));
