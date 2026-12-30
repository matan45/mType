// MYT-655: null defaults for the other element kinds: a value class, an
// abstract class, an interface, a generic class.
value class Point {
    public int x;
    public constructor(int x) { this.x = x; }
}
abstract class Shape {
    public int sides;
    public abstract function area(): int;
}
interface Named {
    function name(): string;
}
class Tag<T> {
    public int v;
}

Point[] points = new Point[16];
points[0] = new Point(3);
print("value class: " + (points[1] == null) + " " + points[0].x);
Shape[] shapes = new Shape[16];
print("abstract: " + (shapes[0] == null));
Named[] names = new Named[16];
print("interface: " + (names[0] == null));
Tag<Point>[] tags = new Tag<Point>[16];
print("generic: " + (tags[0] == null));
Object o = tags;
print("element type kept: " + (o isClassOf Tag<Point>[]));

// Expected output:
// value class: true 3
// abstract: true
// interface: true
// generic: true
// element type kept: true
