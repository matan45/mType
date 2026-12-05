// MYT-619 with MYT-614 (item 1): a user toArray() declared to return the
// interface type List<Int>. The loop is not an array loop (MYT-619), and an
// interface-typed source is a valid for-each source (MYT-614).
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

class Box3 {
    constructor() {
    }
    public function toArray(): List<Int> {
        List<Int> xs = new ArrayList<Int>();
        xs.add(7);
        xs.add(8);
        xs.add(9);
        return xs;
    }
}

function main(): void {
    Box3 b = new Box3();
    int s = 0;
    for (Int v : b.toArray()) {
        s = s + v.getValue();
    }
    print("s=" + s);
}
main();

// Expected output:
// s=24
