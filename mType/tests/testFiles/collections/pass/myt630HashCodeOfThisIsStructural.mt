// MYT-630 item 2: inside a class's own hashCode(), `hashCode(this)` is the
// object's hash without that method (its fields' hash), so `x.hashCode()` and
// the native `hashCode(x)` give the same number. The native calls a declared
// hashCode() (MYT-620); called directly, the method used to run once more
// around it, and the two answers differed.
import * from "../../lib/collections/HashSet.mt";

class Point {
    public int x;
    public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
    public function equals(Point other): bool { return this.x == other.x && this.y == other.y; }
    public function hashCode(): int { return hashCode(this) * 31 + 7; }
}

value class Pair {
    public int a;
    public int b;
    public constructor(int a, int b) { this.a = a; this.b = b; }
    public function hashCode(): int { return hashCode(this) + 1; }
}

Point p = new Point(1, 2);
Point q = new Point(1, 2);
print(p.hashCode() == hashCode(p));
print(p.hashCode() == q.hashCode());

HashSet<Point> set = new HashSet<Point>();
set.add(p);
print(set.contains(q));
set.add(q);
print(set.size());

Pair v = new Pair(3, 4);
print(v.hashCode() == hashCode(v));

int same = 0;
for (int i = 0; i < 3000; i = i + 1) {
    Point r = new Point(i % 5, 1);
    if (r.hashCode() == hashCode(r)) {
        same = same + 1;
    }
}
print(same);

// Expected output:
// true
// true
// true
// 1
// true
// 3000
