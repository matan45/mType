// MYT-734: the literal is an argument.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
function count(Object[] a): int { return a.length; }
print(count([1]));
