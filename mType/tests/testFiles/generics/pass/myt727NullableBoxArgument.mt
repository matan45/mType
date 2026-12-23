// MYT-727: a primitive is boxed for a parameter or field bound to `Int?`.
import * from "../../lib/primitives/Int.mt";
class Holder<T> {
    public T value;
    public constructor(T value) { this.value = value; }
    public function get(): T { return this.value; }
    public function set(T value): void { this.value = value; }
}

Holder<Int?> h = new Holder<Int?>(5);
Int? first = h.get();
if (first != null) { print(first.getValue()); }
h.set(6);
Int? second = h.get();
if (second != null) { print(second.getValue()); }
h.value = 7;
Int? third = h.value;
if (third != null) { print(third.getValue()); }
h.set(null);
print(h.get() == null);
