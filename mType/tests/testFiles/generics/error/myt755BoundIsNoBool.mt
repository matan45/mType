// MYT-755: another bound is no condition.
import * from "../../lib/primitives/Int.mt";
function <T extends Int> describe(T number): string { return number ? "yes" : "no"; }
print(describe(new Int(1)));
