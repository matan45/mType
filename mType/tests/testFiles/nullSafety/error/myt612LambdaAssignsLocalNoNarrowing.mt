// MYT-612: a local that a lambda in the same body assigns is never narrowed
// in that body, even where the lambda is not called (Kotlin's rule: smart
// cast is impossible because the variable is captured by a changing closure).
class Box { public int value; public constructor(int v) { this.value = v; } }
interface Reader { function read(): int; }
function find(int n): Box? { if (n > 0) { return new Box(n); } return null; }

function go(): int {
    Box? b = find(2);
    Reader reset = () -> { b = find(0); return 0; };
    if (b != null) {
        return b.value;
    }
    return reset.read();
}

print(go());
