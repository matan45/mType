// MYT-565 probe 7d (LIMIT, tripwire): the interface declares a NON-nullable
// return `peek(): T`, the implementation widens it to `peek(): T?`, and the
// implements-check accepts it. Return types are compared as strings that
// omit `?`, so `T?` and `T` are treated as equal.
// Design element: base classes and collections implementing the interfaces
// (MYT-573); a nullable/non-nullable mismatch is not caught.
// Tripwire (MYT-596): flips (compile error "has return type") when the implements-check
// compares nullability.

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

// Expected output:
// 6
