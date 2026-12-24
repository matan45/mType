// The comparison `Box < Int > box` was read, and the error was about a bool.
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
