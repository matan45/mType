// MYT-749 error: the elements of an `Int?[]` do not go into an `Int`.
import * from "../../lib/primitives/Int.mt";
Int?[] a = [new Int(1)];
for (Int x : a) { print(x); }
