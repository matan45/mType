// MYT-753: the result of an inferred call through super has a type.
import { Int } from "../../lib/primitives/Int.mt";
import { String } from "../../lib/primitives/String.mt";
class Box<T> {
    public T item;
    public constructor(T item) { this.item = item; }
}
class P {
    public constructor() { }
    public function <T> box(T item): Box<T> { return new Box<T>(item); }
}
class K extends P {
    public constructor() : super() { }
    public function go(): Box<String> { return super.box(new Int(1)); }
}
print(new K().go().item);
