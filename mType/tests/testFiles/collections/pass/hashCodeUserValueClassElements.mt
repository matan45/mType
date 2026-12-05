// MYT-614 (item 4): the native hashCode(x) on a user value class. A value
// object that is not a box hashes by its class name and fields, the way
// value objects compare; it used to hash to 0, so a list of them had one hash
// whatever it held.
import * from "../../lib/collections/ArrayList.mt";

value class Point {
    private int x;
    private int y;

    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }
}

value class Size {
    private int x;
    private int y;

    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }
}

function pointsOf(int x, int y): ArrayList<Point> {
    ArrayList<Point> ps = new ArrayList<Point>();
    ps.add(new Point(x, y));
    return ps;
}

function main(): void {
    print("equal contents: " + (pointsOf(1, 2).hashCode() == pointsOf(1, 2).hashCode()));
    print("different contents: " + (pointsOf(1, 2).hashCode() != pointsOf(3, 4).hashCode()));
    print("field order matters: " + (pointsOf(1, 2).hashCode() != pointsOf(2, 1).hashCode()));

    Point p = new Point(1, 2);
    Size s = new Size(1, 2);
    print("same value, same hash: " + (hashCode(p) == hashCode(new Point(1, 2))));
    print("same fields, other class: " + (hashCode(p) != hashCode(s)));
}
main();

// Expected output:
// equal contents: true
// different contents: true
// field order matters: true
// same value, same hash: true
// same fields, other class: true
