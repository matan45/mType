// MYT-734: a primitive reaches an Object only through its box class, and the
// loops, literals and equals calls whose types fit still work.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class Point {
    public int x;
    public constructor(int x) { this.x = x; }
    public function equals(Point other): bool { return this.x == other.x; }
}

Int five = 5;
Object o = five;
print(o.equals(new Int(5)));
print(o.equals(five));
print(five.equals(5));
print("a".equals("a"));
print(new Point(1).equals(new Point(1)));

Object[] a = [new Int(1), five];
a[0] = new String("s");
print(a[0].toString() + a[1].toString());

Int[] boxed = [1, 2];
boxed[0] = 7;
for (int x : boxed) { print(x + 1); }
for (Int x : boxed) { print(x.toString()); }
int[] ints = [1, 2];
for (float f : ints) { print(f / 4); }
Point[] points = [new Point(3)];
for (Object p : points) { print(((Point) p).x); }

// Expected output:
// true
// true
// true
// true
// true
// s5
// 8
// 3
// 7
// 2
// 0.25
// 0.5
// 3
