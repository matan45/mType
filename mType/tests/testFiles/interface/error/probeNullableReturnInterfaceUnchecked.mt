// MYT-565 probe 7c (flipped by MYT-608): the `T?` result of a call through
// an interface-typed receiver is nullable, so calling a method on it with no
// null check is rejected ("on nullable receiver"), as it is on a class
// receiver (interface/error/probeNullableReturnClassReceiverChecked.mt). It
// used to compile, because the interface signature dropped the declared `?`.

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

