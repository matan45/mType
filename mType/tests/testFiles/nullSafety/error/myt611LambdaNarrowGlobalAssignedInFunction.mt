// MYT-611: a top-level variable that a function assigns can change before a
// top-level lambda runs, so a null check outside the lambda does not hold
// inside it.
class Box { public int value; public constructor(int value) { this.value = value; } }
interface Reader { function read(): int; }
function find(int n): Box? { if (n > 0) { return new Box(n); } return null; }

Box? g = find(3);

function clear(): void { g = null; }

if (g != null) {
    Reader r = () -> g.value;
    clear();
    print(r.read());
}
