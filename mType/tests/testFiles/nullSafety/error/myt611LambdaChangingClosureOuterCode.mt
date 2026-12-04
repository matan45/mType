// MYT-611 tripwire, fixed by MYT-612: OUTER code kept its null check on a
// variable after calling a lambda that assigns it, so `b.value` compiled and
// failed at run time. Now a variable that a lambda in the body assigns is
// never narrowed there (Kotlin's rule): a compile error, "nullable receiver".
class Box { public int value; public constructor(int value) { this.value = value; } }
interface Reader { function read(): int; }
function find(int n): Box? { if (n > 0) { return new Box(n); } return null; }

function go(): int {
    Box? b = new Box(5);
    Reader clear = () -> { b = null; return 0; };
    if (b != null) {
        clear.read();
        return b.value;
    }
    return -1;
}

print(go());
