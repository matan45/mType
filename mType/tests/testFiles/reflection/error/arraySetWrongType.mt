// MYT-557: Array::set of a value that is not of the element type fails
// before the array is touched (IllegalArgumentException, uncaught here).
import * from "../../lib/reflect/Array.mt";

class Tag {
    public constructor() { }
}

int[] ints = new int[3];
Array::set(ints, 0, new Tag());
print("unreachable");
