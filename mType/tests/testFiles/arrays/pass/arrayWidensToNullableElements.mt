// MYT-749: an `Int[]` is an `Int?[]` too: whoever takes one may read null, and
// what it stores through it is found when it is read as an `Int[]` again.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/NullPointerException.mt";

function size(Int?[] values): int { return values.length; }
function drop(Int?[] values): void { values[0] = null; }

Int[] a = [1, 2];
Int?[] wide = a;
print(size(a) + " " + (wide[1] == null));
drop(a);
print(a[1]);
try {
    Int x = a[0];
    print(x);
} catch (NullPointerException e) { print(e.getMessage()); }
