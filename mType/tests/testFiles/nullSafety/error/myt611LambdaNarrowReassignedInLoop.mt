// MYT-611: the condition of a `while` narrows its body, but not a lambda
// created there when the loop assigns the variable again.
class Box { public int value; public constructor(int value) { this.value = value; } }
interface Reader { function read(): int; }
function find(int n): Box? { if (n > 0) { return new Box(n); } return null; }

function go(): int {
    Box? b = find(2);
    Reader r = () -> 0;
    while (b != null) {
        r = () -> b.value;
        b = find(0);
    }
    return r.read();
}

print(go());
