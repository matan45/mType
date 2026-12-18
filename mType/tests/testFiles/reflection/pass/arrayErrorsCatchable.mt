// MYT-557: every Array failure is a typed, catchable exception: a non-array
// or null argument, a value of the wrong type (null for a primitive element
// too), a row of a rectangular array, and a parameterized element of other
// type arguments are IllegalArgumentException; an index out of range (also
// negative) is IndexOutOfBoundsException.
import * from "../../lib/reflect/Array.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Tag {
    public constructor() { }
}

class Box<T> {
    public T value;

    public constructor(T value) {
        this.value = value;
    }
}

int[] ints = new int[3];
int[][] grid = new int[2][2];
Box<Int>[] boxes = new Box<Int>[2];

try {
    Array::getLength(new Tag());
} catch (IllegalArgumentException e) {
    print("non-array: " + e.getMessage());
}
try {
    Array::get(null, 0);
} catch (IllegalArgumentException e) {
    print("null array: " + e.getMessage());
}
try {
    Array::set(ints, 0, new Tag());
} catch (IllegalArgumentException e) {
    print("wrong type: " + e.getMessage());
}
try {
    Array::set(ints, 0, null);
} catch (IllegalArgumentException e) {
    print("null element: " + e.getMessage());
}
try {
    Array::set(grid, 0, new int[2]);
} catch (IllegalArgumentException e) {
    print("row: " + e.getMessage());
}
try {
    Array::set(boxes, 0, new Box<String>(new String("s")));
} catch (IllegalArgumentException e) {
    print("type arguments: " + e.getMessage());
}
try {
    Array::set(ints, 3, new Int(1));
} catch (IndexOutOfBoundsException e) {
    print("past the end: " + e.getMessage());
}
try {
    Array::get(ints, -1);
} catch (IndexOutOfBoundsException e) {
    print("negative: " + e.getMessage());
}
print("unchanged: " + ints[0] + " " + ints[1] + " " + ints[2]);

// Expected output:
// non-array: Array.getLength: Tag is not an array
// null array: Array.get: array is null
// wrong type: Cannot set element of int[] to Tag
// null element: Cannot set element of int[] to null
// row: Cannot replace a row of int[][]: rows are views
// type arguments: Array element type mismatch: cannot assign Box<String> to array of type Box<Int>[]
// past the end: Array index out of bounds: 3 for array of size 3
// negative: Array index out of bounds: -1 for array of size 3
// unchanged: 0 0 0
