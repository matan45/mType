// An Int? may be null: there is no number to count up.
import * from "../../lib/primitives/Int.mt";

function next(Int? value): Int? {
    value++;
    return value;
}

print(next(null));
