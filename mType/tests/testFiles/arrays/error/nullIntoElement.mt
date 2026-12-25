// MYT-749 error: null does not go into an element of an `Int[]`.
import * from "../../lib/primitives/Int.mt";
Int[] a = new Int[1];
a[0] = null;
