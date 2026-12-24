// MYT-741: Promise is a known type, so Box<Promise<Apple>> is compared like any
// other type. It counted as an unknown name, which every box satisfied.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/ClassCastException.mt";

class Apple { public constructor() { } }
class Pear { public constructor() { } }
class Box<T> { public T? item; public constructor(T? item) { this.item = item; } }
class Pair<K, V> { public K? key; public V? value; public constructor() { } }

function toBox(Object o): string {
    try { Box<Promise<Apple>> b = (Box<Promise<Apple>>) o; return "yes"; }
    catch (ClassCastException e) { return e.getMessage(); }
}
print(toBox(new Box<Promise<Apple>>(null)));
print(toBox(new Box<Promise<Pear>>(null)));
print(toBox(new Box<Apple>(null)));
