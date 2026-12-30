// MYT-544: the component of `int[]` is the primitive `int` mirror (MYT-600
// pinned this as an error while primitives had no Class mirror).
import * from "../../lib/reflect/Class.mt";

Class ints = Class::forName("int[]");
Class? element = ints.getComponentType();
if (element != null) {
    print(element.getName());
    print(element.isPrimitive());
    print(element == Class::forName("int"));
}
Class? grid = Class::forName("float[][]").getComponentType();
if (grid != null) {
    print(grid.getName());
    Class? cell = grid.getComponentType();
    if (cell != null) {
        print(cell.getName());
    }
}

// Expected output:
// int
// true
// true
// float[]
// float
