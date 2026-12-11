// MYT-612: a nullable for-each or for-init variable narrows after a null
// check; a null element (an array slot never set) is skipped instead of
// failing.
class Box { public int value; public constructor(int v) { this.value = v; } }
function find(int n): Box? { if (n > 0) { return new Box(n); } return null; }

Box[] boxes = new Box[4];
boxes[0] = new Box(1);
boxes[2] = new Box(5);
int total = 0;
int nulls = 0;
for (Box? b : boxes) {
    if (b != null) {
        total = total + b.value;
    } else {
        nulls = nulls + 1;
    }
}
print(total + " " + nulls);

int steps = 0;
Box? next = null;
for (Box? c = find(3); c != null; c = next) {
    steps = steps + c.value;
    next = find(c.value - 1);
}
print(steps);

// Expected output:
// 6 2
// 6
