// MYT-611: `a[i].field = v` on an element that was never assigned fails with
// the interpreter's error in JIT-compiled code (see the read variant).
class Box {
    public int value;
    public constructor(int v) { this.value = v; }
}

function write(Box[] a, int i, int v): int {
    a[i].value = v;
    return v;
}

Box[] boxes = new Box[2];
boxes[0] = new Box(3);
int t = 0;
for (int i = 0; i < 300; i = i + 1) {
    t = t + write(boxes, 0, 3);
}
print(t);
print(write(boxes, 1, 5));
