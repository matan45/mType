// MYT-565 probe 7: a generic interface method returns `T?`; it is called
// through an interface-typed receiver and the result is flow-narrowed after a
// null check, for both a hit and a miss.
// Design element: nullable stream results such as findFirst / min / max
// (MYT-578).

import * from "../../lib/primitives/Int.mt";

interface Holder<T> {
    function find(int key): T?;
}

class OneHolder<T> implements Holder<T> {
    private T item;
    public constructor(T item) { this.item = item; }
    public function find(int key): T? {
        if (key == 0) {
            return this.item;
        }
        return null;
    }
}

Holder<Int> h = new OneHolder<Int>(new Int(5));
Int? hit = h.find(0);
if (hit != null) {
    print(hit.getValue());
} else {
    print("none");
}
Int? miss = h.find(1);
if (miss != null) {
    print(miss.getValue());
} else {
    print("none");
}

// Expected output:
// 5
// none
