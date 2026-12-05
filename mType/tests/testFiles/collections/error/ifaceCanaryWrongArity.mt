// MYT-566, was the canary of MYT-614 (item 3): calling an interface method
// with the wrong number of arguments compiled. On an ArrayList<Int> receiver,
// xs.add(1, 2) is the compile error "Method 'add' expects 1 parameter(s) but
// got 2"; through List<Int> it compiled and failed only at run time with
// "Instance method not found: add with 2 arguments in class ArrayList". The
// interface receiver now gets the class receiver's compile-time message, which
// the test pins.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

function main(): void {
    List<Int> xs = new ArrayList<Int>();
    xs.add(1, 2);
}
main();
