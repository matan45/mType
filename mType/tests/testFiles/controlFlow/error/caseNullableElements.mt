// MYT-749 error: a type pattern asks for the array, not for its elements.
import * from "../../lib/primitives/Int.mt";
function f(Object o): int {
    match (o) {
        case Int?[] q -> return q.length;
        default -> return 0;
    }
    return 0;
}
print(f(new Int[1]));
