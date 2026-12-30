// MYT-732, MYT-749: a `?` inside a type argument may be left out, also that of
// the elements of an array. The null is found where the element is read.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/NullPointerException.mt";
class Box<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}
Int?[] some = [1, null];
Box<Int[]> box = new Box<Int?[]>(some);
print(box.value[0] + 1);
try { print(box.value[1] + 1); } catch (NullPointerException _e) { print("an element is null"); }
