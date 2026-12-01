// MYT-603 (2): a call with explicit method type arguments on a generic
// receiver. The compiler pushed the method's bindings ({U: Tag}) on top of
// the receiver's ({T: Int}) and resolved parameter types against the top map
// only, so the `T x` parameter stayed "T": an int argument was rejected
// ("Cannot pass primitive types to generic parameters") instead of being
// auto-boxed to Int. Both maps are now visible.

import * from "../../lib/primitives/Int.mt";

class Tag {
    public constructor() {}
}

class Bx<T> {
    public T value;
    public constructor(T value) { this.value = value; }

    public function <U> put2(T x, U tag): int {
        this.value = x;
        return 1;
    }
}

Bx<Int> bi = new Bx<Int>(new Int(1));
print(bi.put2<Tag>(5, new Tag()));
print(bi.value.getValue());

// Expected output:
// 1
// 5
