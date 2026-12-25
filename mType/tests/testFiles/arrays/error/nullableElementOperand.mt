// MYT-749 error: an element of an `Int?[]` is an `Int?`.
import * from "../../lib/primitives/Int.mt";
Int?[] a = [new Int(1)];
print(a[0] + 1);
