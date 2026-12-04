// MYT-612: an assignment written before the lambda still runs after it when
// both are in an inner loop: the next inner iteration assigns the variable
// the previous iteration's lambda captured.
class Box { public int value; public constructor(int v) { this.value = v; } }
interface Reader { function read(): int; }

function go(): int {
    Reader[] rs = new Reader[2];
    for (int i = 0; i < 2; i = i + 1) {
        Box b = new Box(0);
        for (int j = 0; j < 2; j = j + 1) {
            b = new Box(j);
            rs[j] = () -> b.value;
        }
    }
    return rs[0].read();
}

print(go());
