// MYT-643 (with MYT-111): an exception thrown by a method reached through
// Method.invoke is caught two frames below the reflective call. The frame in
// between, middle(), holds stack-allocated objects and locals. The handler
// used to unwind middle() inside the reflective call, releasing its objects
// to the pool, and the call then put a copy of middle()'s frame back, so the
// same objects were released a second time when the exception reached the
// catch. Objects allocated after the catch could then share storage.
// MYT-552: the target's exception arrives wrapped in InvocationTargetException
// (an Exception, so the catch still matches); its message names the cause.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/Exception.mt";

class Point {
    public int x;
    public int y;

    public constructor(int px, int py) {
        x = px;
        y = py;
    }
}

class Boomer {
    public constructor() { }

    public function boom(): void {
        throw new Exception("kaboom");
    }
}

function middle(Method m, Object target, Object[] noArgs): int {
    Point first = new Point(1, 2);
    Point second = new Point(3, 4);
    int local = first.x + first.y + second.x + second.y;
    m.invoke(target, noArgs);
    return local;
}

// Two objects alive at once must be two objects.
function distinctPair(int seed): bool {
    Point a = new Point(seed, seed);
    Point b = new Point(seed + 1, seed + 1);
    a.x = -1;
    return b.x == seed + 1 && a.x == -1;
}

Class cls = Class::forName("Boomer");
Method m = cls.getDeclaredMethod("boom", 0);
Object[] noArgs = new Object[0];
Object inst = cls.getDeclaredConstructor(0).newInstance(noArgs);

int before = 42;
try {
    int never = middle(m, inst, noArgs);
    print("FAIL: no exception propagated, middle returned " + never);
} catch (Exception e) {
    print("caught: " + e.getMessage() + ", before=" + before);
}

bool allDistinct = true;
for (int i = 0; i < 40; i++) {
    if (!distinctPair(i)) {
        allDistinct = false;
    }
}
print("pairs distinct: " + allDistinct);

Point[] kept = new Point[40];
for (int i = 0; i < 40; i++) {
    kept[i] = new Point(i, i);
}
int aliased = 0;
for (int i = 0; i < 40; i++) {
    if (kept[i].x != i) {
        aliased++;
    }
}
print("aliased: " + aliased);

// Expected output:
// caught: Exception: kaboom, before=42
// pairs distinct: true
// aliased: 0
