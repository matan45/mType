// MYT-619: for-each over a user method that is named toArray() but returns an
// ArrayList. The compiler used to treat any call named toArray() as an array
// source, whatever it returned, so this loop was lowered to ARRAY_LENGTH /
// ARRAY_GET and failed at run time with "ARRAY_LENGTH_LOCAL: Invalid array
// type". The call's type decides now; the name only decides when the type is
// unknown.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";

class Bag {
    constructor() {
    }
    public function toArray(): ArrayList<Int> {
        ArrayList<Int> xs = new ArrayList<Int>();
        xs.add(5);
        return xs;
    }
}

function main(): void {
    Bag b = new Bag();
    int s = 0;
    for (Int v : b.toArray()) {
        s = s + v.getValue();
    }
    print("s=" + s);
}
main();

// Expected output:
// s=5
