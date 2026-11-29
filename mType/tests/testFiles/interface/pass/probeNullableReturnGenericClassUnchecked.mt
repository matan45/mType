// MYT-565 probe 7e (LIMIT, tripwire): same as probe 7c but through a GENERIC
// CLASS receiver (OneHolder<Int>), showing the lost nullability is not
// interface-specific: the `T?` result is not treated as nullable on any
// receiver whose type carries type arguments.
// Design element: nullable results returned by the concrete collections and
// StreamImpl (MYT-573 / MYT-578).
// Tripwire (MYT-596): flips (compile error "on nullable receiver") when `T?` survives
// through generic receivers.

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

OneHolder<Int> oh = new OneHolder<Int>(new Int(5));
print(oh.find(0).getValue());

// Expected output:
// 5
