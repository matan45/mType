// MYT-611 had this as an error: every iteration wrote the one variable all
// lambdas shared, so a null check outside the lambda did not hold inside it.
// MYT-612: a variable declared in the loop is a new variable per iteration,
// captured by value, so the check holds and the first lambda reads its own
// iteration's box (2).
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

// Expected output:
// 2
