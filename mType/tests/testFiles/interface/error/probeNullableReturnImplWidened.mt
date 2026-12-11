// MYT-565 probe 7d, flipped by MYT-596: the interface declares a NON-nullable
// return `peek(): T` and the implementation widens it to `peek(): T?`. The
// implements-check rejects it: a caller holding the interface uses the result
// without a null check. It was accepted, because return types were compared
// as strings that omit `?`.
// Design element: base classes and collections implementing the interfaces
// (MYT-573).

import * from "../../lib/primitives/Int.mt";

interface Holder<T> {
    function peek(): T;
}

class MaybeHolder<T> implements Holder<T> {
    private T item;
    public constructor(T item) { this.item = item; }
    public function peek(): T? { return this.item; }
}

Holder<Int> h = new MaybeHolder<Int>(new Int(6));
Int v = h.peek();
print(v.getValue());

// Expected error: Method 'peek' in class 'MaybeHolder' has return type 'T?' but
// interface 'Holder<T>' requires the non-nullable 'T'
