import * from "../../lib/primitives/Int.mt";

// Objects that do not leave the script's own frame are still there after a
// wait at the top level.
function async slow(int i): Promise<Int> { await delay(1); return new Int(i); }

class Point {
    public int x;
    public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
    public function sum(): int { return this.x + this.y; }
}

Point a = new Point(3, 4);
print(a.sum());
await delay(1);
Point b = new Point(30, 40);
Point c = new Point(300, 400);
print(a.sum() + " " + b.sum() + " " + c.sum());
int total = 0;
for (int i = 0; i < 5; i++) {
    Point p = new Point(i, 1);
    total = total + (await slow(i)).getValue() + p.sum();
}
print(total + " " + a.sum() + " " + b.sum() + " " + c.sum());
