// MYT-753: a type pattern with type arguments (it was a compile error).
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Box.mt";

function kind(Object x): string {
    match (x) {
        case Int n -> { return "Int"; }
        case Box<Int> box -> { return "Box"; }
        default -> { return "Object"; }
    }
}
print(kind(new Int(1)));
