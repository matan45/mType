// MYT-738: objects that live in a block and never leave it, with exceptions and
// jumps that leave the block early. The finally block may still use those made
// before its try; the ones made inside are given back.
import * from "../../lib/exceptions/Exception.mt";

class Point {
    public int x;
    public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
    public function sum(): int { return this.x + this.y; }
}

function check(int i): int {
    if (i % 3 == 0) { throw new Exception("three"); }
    return i;
}

function caughtInTheBlock(int rounds): int {
    int total = 0;
    for (int i = 0; i < rounds; i++) {
        Point outside = new Point(i, 1);
        try {
            Point inside = new Point(i, 2);
            total = (total + inside.sum() + check(i)) % 100003;
        } catch (Exception e) {
            Point inCatch = new Point(7, 7);
            total = total + inCatch.sum();
        }
        total = (total + outside.sum()) % 100003;
    }
    return total;
}

function leftByJumps(int rounds): int {
    int total = 0;
    for (int i = 0; i < rounds; i++) {
        Point outside = new Point(i, 5);
        try {
            Point inside = new Point(i, 3);
            if (inside.sum() == rounds) { break; }
            if (i % 2 == 0) { continue; }
            total = total + 1;
        } finally {
            Point inFinally = new Point(100, 200);
            total = (total + outside.sum() + inFinally.sum()) % 100003;
        }
    }
    return total;
}

function returned(int i): int {
    Point outside = new Point(i, 5);
    try {
        Point inside = new Point(i, 3);
        return inside.sum() * 1000;
    } finally {
        Point other = new Point(1, 1);
        print("still " + outside.sum() + " and " + other.sum());
    }
}

function outOfSwitch(int k): int {
    int total = 0;
    for (int i = 0; i < 100; i++) {
        switch (k) {
            case 1: {
                Point p = new Point(i, 1);
                total = total + p.sum();
                break;
            }
            default: {
                Point q = new Point(i, 2);
                total = total + q.sum() * 2;
            }
        }
        Point after = new Point(i, i);
        total = total + after.sum();
    }
    return total;
}

print(caughtInTheBlock(4000));
print(leftByJumps(4000));
print(returned(4));
print(outOfSwitch(1));
print(outOfSwitch(2));
