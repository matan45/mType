// MYT-752: the inferred type is checked: this was accepted in a bare call.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class Box<T> { public T item; public constructor(T item) { this.item = item; } }
class Maker {
    public constructor() { }
    public function <T> box(T item): Box<T> { return new Box<T>(item); }
    public function wrong(): Box<Int> { return box(new String("text")); }
}
print(new Maker().wrong().item.getValue());
