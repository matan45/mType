// MYT-611: another lambda that assigns the variable can run at any time, so
// a null check outside a lambda does not hold inside it.
class Box { public int value; public constructor(int value) { this.value = value; } }
interface Reader { function read(): int; }
function find(int n): Box? { if (n > 0) { return new Box(n); } return null; }

function go(): int {
    Box? b = find(5);
    Reader clear = () -> { b = null; return 0; };
    if (b != null) {
        Reader r = () -> b.value;
        clear.read();
        return r.read();
    }
    return -1;
}

print(go());
