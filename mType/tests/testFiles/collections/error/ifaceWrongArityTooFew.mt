// MYT-614 (item 3): too few arguments to a method the receiver interface
// declares itself. List.set takes (int index, T item); the call used to
// compile and fail at run time with "Instance method not found: set with 1
// arguments in class ArrayList". Pinned to the compile-time message, the one
// a class-typed receiver gets.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

function main(): void {
    List<Int> xs = new ArrayList<Int>();
    xs.add(1);
    xs.set(0);
}
main();
