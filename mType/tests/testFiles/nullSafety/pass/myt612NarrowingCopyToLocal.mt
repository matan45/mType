// MYT-612: the way to narrow a variable that a lambda or function assigns is
// to copy it to a local first; a variable nothing else assigns still narrows.
class Box { public int value; public constructor(int v) { this.value = v; } }
interface Reader { function read(): int; }
function find(int n): Box? { if (n > 0) { return new Box(n); } return null; }

Box? current = find(4);
function clear(): void { current = null; }

function go(): int {
    Box? b = find(2);
    Reader reset = () -> { b = find(0); return 0; };
    Box? copy = b;
    int total = 0;
    if (copy != null) {
        reset.read();
        total = total + copy.value;
    }
    Box? stable = find(5);
    if (stable != null) {
        total = total + stable.value;
    }
    return total;
}

Box? snapshot = current;
clear();
if (snapshot != null) {
    print(snapshot.value);
}
print(go());

// Expected output:
// 4
// 7
