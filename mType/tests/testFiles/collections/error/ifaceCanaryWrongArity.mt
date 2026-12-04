// MYT-566 CANARY MYT-614 (item 3): calling an interface method with the wrong
// number of arguments compiles. On an ArrayList<Int> receiver, xs.add(1, 2) is
// the compile error "Method 'add' expects 1 parameter(s) but got 2"; through
// List<Int> it compiles and fails only at run time with "Instance method not
// found: add with 2 arguments in class ArrayList"
// (CompileTimeValidator::hasMethodInInterfaceHierarchy checks the name only).
// Pinned to the class receiver's compile-time message (the harness matches the
// substring only); adjust the pin if the fix words the error differently.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

function main(): void {
    List<Int> xs = new ArrayList<Int>();
    xs.add(1, 2);
}
main();
