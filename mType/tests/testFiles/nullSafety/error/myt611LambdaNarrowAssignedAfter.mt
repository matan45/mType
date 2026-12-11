// MYT-611: a lambda captures by reference and runs later, so a null check
// made outside it does not hold inside it when the variable is assigned after
// the lambda is created. This used to compile and fail at run time
// ("GET_FIELD_TYPED requires an object instance").
class Box { public int value; public constructor(int value) { this.value = value; } }
interface Reader { function read(): int; }
function find(int n): Box? { if (n > 0) { return new Box(n); } return null; }

function go(): int {
    Box? b = new Box(5);
    if (b != null) {
        Reader r = () -> b.value;
        b = null;
        return r.read();
    }
    return -1;
}

print(go());
