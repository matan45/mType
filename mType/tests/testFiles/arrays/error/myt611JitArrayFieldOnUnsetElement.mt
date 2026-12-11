// MYT-611: `a[i].field` on an element that was never assigned fails with the
// interpreter's error in JIT-compiled code. The compiled helper dereferenced
// the missing element and crashed the process.
class Box {
    public int value;
    public constructor(int v) { this.value = v; }
}

function read(Box[] a, int i): int {
    return a[i].value;
}

Box[] boxes = new Box[2];
boxes[0] = new Box(3);
int t = 0;
for (int i = 0; i < 300; i = i + 1) {
    t = t + read(boxes, 0);
}
print(t);
print(read(boxes, 1));
