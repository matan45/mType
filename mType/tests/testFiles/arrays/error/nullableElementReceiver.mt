// MYT-749 error: a call on an element that may be null.
import * from "../../lib/primitives/Int.mt";
Int?[] a = [new Int(1)];
print(a[0].getValue());
