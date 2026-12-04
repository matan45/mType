// MYT-611: `(int)` of an Object holding a Float box is an error, not a
// numeric conversion: the box is not an Int.
import * from "../../lib/primitives/Float.mt";

Object o = new Float(1.5);
int x = (int) o;
print(x);
