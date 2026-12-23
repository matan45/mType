value class Point { public int n; public constructor(int n) { this.n = n; } }
class Shape { public final Point center; public constructor(Point p) { this.center = p; } }
class Work<S extends Shape> {
    public constructor() {}
    public function move(S s): void { s.center.n = 2; }
}
new Work<Shape>().move(new Shape(new Point(1)));
