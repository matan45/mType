// MYT-565 probe 7e (flipped by MYT-608): same as probe 7c through a GENERIC
// CLASS receiver (OneHolder<Int>): the `T?` result is nullable, so calling a
// method on it with no null check is rejected ("on nullable receiver"). It
// used to compile on any receiver whose type carries type arguments.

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

