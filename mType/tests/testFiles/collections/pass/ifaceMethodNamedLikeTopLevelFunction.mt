// MYT-614 (item 2): a script declares a top-level function named like a
// collection method. A call through an interface-typed receiver resolves to
// the bare method name, and the compiler used to take the top-level function
// of that name for the callee: xs.add(3) on a List<Int> was rejected with
// "Method 'add' expects 2 parameter(s) but got 1".
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

function add(int a, int b, int c): int {
    return a + b + c;
}

function size(string s): int {
    return 99;
}

function main(): void {
    List<Int> xs = new ArrayList<Int>();
    xs.add(3);
    xs.add(new Int(4));
    print("size=" + xs.size());
    print("first=" + xs.get(0).getValue());
    print("top-level add=" + add(1, 2, 3));
    print("top-level size=" + size("x"));
}
main();

// Expected output:
// size=2
// first=3
// top-level add=6
// top-level size=99
