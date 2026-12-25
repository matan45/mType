// MYT-749: an element that was never set is named where it is read.
import * from "../../lib/primitives/Int.mt";
Int[] a = new Int[2];
a[0] = 1;
print(a[0] < 3);
print(a[1] < 3);
