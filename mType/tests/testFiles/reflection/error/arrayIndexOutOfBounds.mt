// MYT-557: Array::get past the end throws IndexOutOfBoundsException with the
// message compiled code gives (uncaught here).
import * from "../../lib/reflect/Array.mt";

int[] ints = new int[4];
Array::get(ints, 4);
print("unreachable");
