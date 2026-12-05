// MYT-619: a user toArray() that returns a LinkedList. Unlike the ArrayList
// case (forEachUserToArrayNonArray.mt), which is lowered to the ArrayList
// fast path, this source takes the iterator path.
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/primitives/Int.mt";

class Chain {
    constructor() {
    }
    public function toArray(): LinkedList<Int> {
        LinkedList<Int> xs = new LinkedList<Int>();
        xs.add(new Int(1));
        xs.add(new Int(2));
        xs.add(new Int(3));
        return xs;
    }
}

function main(): void {
    Chain c = new Chain();
    string out = "";
    for (Int v : c.toArray()) {
        out = out + v.getValue();
    }
    print("out=" + out);
}
main();

// Expected output:
// out=123
