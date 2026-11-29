// MYT-565 probe 7c (LIMIT, tripwire): the `T?` result of a call through an
// interface-typed receiver is NOT treated as nullable, so a method can be
// called on it with no null check. The value is non-null here, so it runs.
// Control: on a non-generic class receiver the same shape is rejected
// (interface/error/probeNullableReturnClassReceiverChecked.mt).
// Design element: nullable stream results (MYT-578) narrow correctly
// (probe 7) but are not enforced.
// Tripwire (MYT-596): flips (compile error "on nullable receiver") when `T?` survives
// through interface receivers.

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
print(h.find(0).getValue());

// Expected output:
// 5
