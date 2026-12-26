// MYT-752: a class may have the name of a type parameter. A cast and isClassOf
// in a generic method called with nothing but a lambda to say what T is do not
// know it; they used to take the class of that name for it, as written in Box<T>
// and T[].
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/ClassCastException.mt";

class T { public constructor() { } }
class Pear { public constructor() { } }
class Box<E> { public E? item; public constructor(E? item) { this.item = item; } }
class Pair<K, V> { public constructor() { } }

interface Same<T> { function of(T one): T; }
interface Caster {
    function <T> toBox(Object o, Same<T> same): string;
    function <T> toRow(Object o, Same<T> same): string;
    function <T> toPair(Object o, Same<T> same): string;
    function <T> isBox(Object o, Same<T> same): bool;
    function <T> isRow(Object o, Same<T> same): bool;
    function <T> deeper(Object o, Same<T> same): string;
}
class PlainCaster implements Caster {
    public constructor() { }
    public function <T> toBox(Object o, Same<T> same): string {
        try { Box<T> box = (Box<T>) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
    }
    public function <T> toRow(Object o, Same<T> same): string {
        try { T[] row = (T[]) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
    }
    public function <T> toPair(Object o, Same<T> same): string {
        try { Pair<T, Pear> pair = (Pair<T, Pear>) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
    }
    public function <T> isBox(Object o, Same<T> same): bool { return o isClassOf Box<T>; }
    public function <T> isRow(Object o, Same<T> same): bool { return o isClassOf T[]; }
    // Box<T> is the type argument of another call.
    public function <T> deeper(Object o, Same<T> same): string { return castTo<Box<T>>(o); }
}
function <U> castTo(Object o): string {
    try { Box<U> box = (Box<U>) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
}

Caster c = new PlainCaster();
Object pears = new Box<Pear>(new Pear());
Object ofClassT = new Box<T>(new T());
print("T is not known");
print(c.toBox(pears, x -> x) + ", " + c.toBox(ofClassT, x -> x));
print(c.toRow(new Pear[1], x -> x) + ", " + c.toRow(new T[1], x -> x));
print(c.toPair(new Pair<Pear, Pear>(), x -> x) + ", " + c.toPair(new Pair<Pear, T>(), x -> x));
print(c.isBox(pears, x -> x) + " " + c.isBox(ofClassT, x -> x) + " " + c.isRow(new Pear[1], x -> x) + " " + c.isRow(new T[1], x -> x));
print(c.deeper(new Box<Box<Pear>>(null), x -> x) + ", " + c.deeper(new Box<Pear>(null), x -> x));
print("T is Pear");
print(c.toBox<Pear>(pears, x -> x) + ", " + c.toBox<Pear>(ofClassT, x -> x));
print(c.toRow<Pear>(new Pear[1], x -> x) + ", " + c.toRow<Pear>(new T[1], x -> x));
print(c.isBox<Pear>(pears, x -> x) + " " + c.isBox<Pear>(ofClassT, x -> x) + " " + c.isRow<Pear>(new Pear[1], x -> x) + " " + c.isRow<Pear>(new T[1], x -> x));
print(c.deeper<Pear>(new Box<Box<Pear>>(null), x -> x) + ", " + c.deeper<Pear>(new Box<Box<T>>(null), x -> x));
print("T is the class");
print(c.toBox<T>(pears, x -> x) + ", " + c.toBox<T>(ofClassT, x -> x));
print(c.isBox<T>(pears, x -> x) + " " + c.isBox<T>(ofClassT, x -> x) + " " + (ofClassT isClassOf Box<T>) + " " + (pears isClassOf Box<T>));
