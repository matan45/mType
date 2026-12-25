// MYT-749 error: a T that is bound to a class without `?` does not take null.
import * from "../../lib/primitives/Int.mt";

class Box<T> {
    public T item;
    public constructor(T item) { this.item = item; }
}

print(new Box<Int>(null).item);
