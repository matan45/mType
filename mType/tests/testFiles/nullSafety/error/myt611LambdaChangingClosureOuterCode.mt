// MYT-611 TRIPWIRE (not fixed here; tracked in MYT-612): the
// mirror image of the lambda-body fix. OUTER code keeps its null check on a
// variable after calling a lambda that assigns it, so `b.value` compiles and
// fails at run time. This fixture pins today's run-time error. When outer
// code learns that a call can run a lambda that assigns a narrowed variable,
// this becomes a compile error ("nullable receiver"): update the pin then.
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
