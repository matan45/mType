// MYT-752: a class may have the name of a type parameter. A cast and isClassOf
// in a generic method called without type arguments do not know what T is; they
// used to take the class of that name for it, as written in Box<T> and T[].
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/ClassCastException.mt";

class T { public constructor() { } }
class Pear { public constructor() { } }
class Box<E> { public E? item; public constructor(E? item) { this.item = item; } }
class Pair<K, V> { public constructor() { } }

interface Caster {
    function <T> toBox(Object o): string;
    function <T> toRow(Object o): string;
    function <T> toPair(Object o): string;
    function <T> isBox(Object o): bool;
    function <T> isRow(Object o): bool;
    function <T> deeper(Object o): string;
}
class PlainCaster implements Caster {
    public constructor() { }
    public function <T> toBox(Object o): string {
        try { Box<T> box = (Box<T>) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
    }
    public function <T> toRow(Object o): string {
        try { T[] row = (T[]) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
    }
    public function <T> toPair(Object o): string {
        try { Pair<T, Pear> pair = (Pair<T, Pear>) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
    }
    public function <T> isBox(Object o): bool { return o isClassOf Box<T>; }
    public function <T> isRow(Object o): bool { return o isClassOf T[]; }
    // Box<T> is the type argument of another call.
    public function <T> deeper(Object o): string { return castTo<Box<T>>(o); }
}
function <U> castTo(Object o): string {
    try { Box<U> box = (Box<U>) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
}

Caster c = new PlainCaster();
Object pears = new Box<Pear>(new Pear());
Object ofClassT = new Box<T>(new T());
print("T is not known");
print(c.toBox(pears) + ", " + c.toBox(ofClassT));
print(c.toRow(new Pear[1]) + ", " + c.toRow(new T[1]));
print(c.toPair(new Pair<Pear, Pear>()) + ", " + c.toPair(new Pair<Pear, T>()));
print(c.isBox(pears) + " " + c.isBox(ofClassT) + " " + c.isRow(new Pear[1]) + " " + c.isRow(new T[1]));
print(c.deeper(new Box<Box<Pear>>(null)) + ", " + c.deeper(new Box<Pear>(null)));
print("T is Pear");
print(c.toBox<Pear>(pears) + ", " + c.toBox<Pear>(ofClassT));
print(c.toRow<Pear>(new Pear[1]) + ", " + c.toRow<Pear>(new T[1]));
print(c.isBox<Pear>(pears) + " " + c.isBox<Pear>(ofClassT) + " " + c.isRow<Pear>(new Pear[1]) + " " + c.isRow<Pear>(new T[1]));
print(c.deeper<Pear>(new Box<Box<Pear>>(null)) + ", " + c.deeper<Pear>(new Box<Box<T>>(null)));
print("T is the class");
print(c.toBox<T>(pears) + ", " + c.toBox<T>(ofClassT));
print(c.isBox<T>(pears) + " " + c.isBox<T>(ofClassT) + " " + (ofClassT isClassOf Box<T>) + " " + (pears isClassOf Box<T>));
