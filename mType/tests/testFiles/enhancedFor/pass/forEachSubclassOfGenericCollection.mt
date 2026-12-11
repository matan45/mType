// MYT-614 (item 1): for-each over a subclass of a generic collection. Its
// Iterable<Int> is reached through the parent class's type arguments
// (IntList -> ArrayList<Int> -> List<Int> -> Collection<Int> -> Iterable<Int>).
// The source used to be reported as "does not implement Iterable<T>": the
// parent was looked up by its full spelling, `ArrayList<Int>`.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";

class IntList extends ArrayList<Int> {
    public constructor() : super() {
    }
}

function main(): void {
    IntList xs = new IntList();
    xs.add(new Int(1));
    xs.add(new Int(2));
    xs.add(new Int(3));
    int sum = 0;
    for (Int v : xs) {
        sum = sum + v.getValue();
    }
    print("sum=" + sum);
}
main();

// Expected output:
// sum=6
