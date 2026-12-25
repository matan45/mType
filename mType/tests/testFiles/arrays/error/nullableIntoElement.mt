// MYT-749 error: nor does a value that may be null.
import * from "../../lib/primitives/Int.mt";
function find(): Int? { return null; }
Int[] a = new Int[1];
a[0] = find();
