// MYT-612: the `?` on a for-each variable is kept. `b` is nullable, so
// `b.value` needs a null check; it compiled and failed at run time on a null
// element.
class Box { public int value; public constructor(int v) { this.value = v; } }

Box[] boxes = new Box[3];
boxes[0] = new Box(1);
int total = 0;
for (Box? b : boxes) {
    total = total + b.value;
}
print(total);
