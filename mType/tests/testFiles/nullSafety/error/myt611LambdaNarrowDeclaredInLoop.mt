// MYT-611: a variable declared in a loop around the lambda is written again
// by every iteration (the lambdas share it), so a null check outside the
// lambda does not hold inside it: the lambda of the first iteration runs
// after a later iteration stored null.
class Box { public int value; public constructor(int value) { this.value = value; } }
interface Reader { function read(): int; }
function find(int n): Box? { if (n > 0) { return new Box(n); } return null; }

function go(): int {
    Reader[] rs = new Reader[3];
    for (int i = 0; i < 3; i = i + 1) {
        Box? b = find(2 - i);
        if (b != null) { rs[i] = () -> b.value; }
    }
    return rs[0].read();
}

print(go());
