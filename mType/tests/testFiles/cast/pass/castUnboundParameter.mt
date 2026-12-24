// MYT-741: a generic method called on an interface without type arguments does
// not know its T. A cast to T leaves the value as it is, and T is passed over
// inside a composite, where the other arguments are still compared. It used to
// take the T of whatever caller had one.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/ClassCastException.mt";

class Apple { public constructor() { } }
class Pear { public constructor() { } }
class Box<T> { public T? item; public constructor(T? item) { this.item = item; } }
class Pair<K, V> { public K? key; public V? value; public constructor() { } }

interface Caster {
    function <T> alone(Object o): string;
    function <T> inPair(Object o): string;
    function <T> inRow(Object o): string;
}
class PlainCaster implements Caster {
    public constructor() { }
    public function <T> alone(Object o): string {
        try { T one = (T) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
    }
    public function <T> inPair(Object o): string {
        try { Pair<Pear, T> p = (Pair<Pear, T>) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
    }
    public function <T> inRow(Object o): string {
        try { T[] row = (T[]) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
    }
}
class Runner<T> {
    public constructor() { }
    public function run(Caster c): void {
        print(c.alone(new Pear()));
        print(c.inPair(new Pair<Pear, Pear>()));
        print(c.inPair(new Pair<Apple, Pear>()));
        print(c.inRow(new Pear[1]));
        print(c.inRow(new Pear()));
        print(c.alone<Apple>(new Pear()));
    }
}
new Runner<Apple>().run(new PlainCaster());
