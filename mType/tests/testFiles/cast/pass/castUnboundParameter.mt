// MYT-741: a generic method called on an interface with nothing but a lambda to
// say what its T is does not know it. A cast to T leaves the value as it is, and
// T is passed over inside a composite, where the other arguments are still
// compared. It used to take the T of whatever caller had one.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/ClassCastException.mt";

class Apple { public constructor() { } }
class Pear { public constructor() { } }
class Box<T> { public T? item; public constructor(T? item) { this.item = item; } }
class Pair<K, V> { public K? key; public V? value; public constructor() { } }

interface Same<T> { function of(T one): T; }
interface Caster {
    function <T> alone(Object o, Same<T> same): string;
    function <T> inPair(Object o, Same<T> same): string;
    function <T> inRow(Object o, Same<T> same): string;
}
class PlainCaster implements Caster {
    public constructor() { }
    public function <T> alone(Object o, Same<T> same): string {
        try { T one = (T) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
    }
    public function <T> inPair(Object o, Same<T> same): string {
        try { Pair<Pear, T> p = (Pair<Pear, T>) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
    }
    public function <T> inRow(Object o, Same<T> same): string {
        try { T[] row = (T[]) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
    }
}
class Runner<T> {
    public constructor() { }
    public function run(Caster c): void {
        print(c.alone(new Pear(), x -> x));
        print(c.inPair(new Pair<Pear, Pear>(), x -> x));
        print(c.inPair(new Pair<Apple, Pear>(), x -> x));
        print(c.inRow(new Pear[1], x -> x));
        print(c.inRow(new Pear(), x -> x));
        print(c.alone<Apple>(new Pear(), x -> x));
    }
}
new Runner<Apple>().run(new PlainCaster());
