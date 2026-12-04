// MYT-612: the ticket's shape. A lambda capturing a nullable for-each
// variable cannot read its field without a null check.
class Box { public int value; public constructor(int v) { this.value = v; } }
interface Reader { function read(): int; }

function go(): int {
    Box[] boxes = [new Box(1), new Box(2)];
    Reader[] rs = new Reader[2];
    int i = 0;
    for (Box? b : boxes) {
        rs[i] = () -> b.value;
        i = i + 1;
    }
    return rs[0].read();
}

print(go());
