// MYT-611: a null check made inside the lambda holds there, whatever happens
// to the captured variable outside: the lambda checks each time it runs.
class Box { public int value; public constructor(int value) { this.value = value; } }
interface Reader { function read(): int; }
function find(int n): Box? { if (n > 0) { return new Box(n); } return null; }

function go(): int {
    Box? b = find(7);
    Reader r = () -> { if (b != null) { return b.value; } return -1; };
    int first = r.read();
    b = null;
    return first + r.read();
}

print(go());

// Expected output:
// 6
