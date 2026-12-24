// MYT-741: a type parameter that has the name of a class stands for its
// binding in a cast, not for the class.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/ClassCastException.mt";

class A { public constructor() { } }
class Apple { public constructor() { } }
class Pear { public constructor() { } }
class Box<T> { public T? item; public constructor(T? item) { this.item = item; } }
class Pair<K, V> { public K? key; public V? value; public constructor() { } }

function <A> box(Object o): string {
    try { Box<A> b = (Box<A>) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
}
function <A> row(Object o): string {
    try { A[] r = (A[]) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
}
print(box<Apple>(new Box<Apple>(null)));
print(box<Apple>(new Box<A>(null)));
print(row<Apple>(new Apple[1]));
print(row<Apple>(new A[1]));
