// MYT-752: `new Box<T>()` in a generic method called without type arguments
// makes a box of nobody knows what. It used to record the name T, so a class of
// that name was taken for it, and getClass() and JSON looked for such a class.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/ClassCastException.mt";
import * from "../../lib/json/Json.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Array.mt";
import * from "../../lib/reflect/Class.mt";

class T { public constructor() { } }
class Pear { public constructor() { } }
class Box<E> {
    public E? item;
    public constructor(E? item) { this.item = item; }
    public function takes(Object o): string {
        try { E one = (E) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
    }
    public function again(): Box<E> { return new Box<E>(null); }
}
class Pair<K, V> { public constructor() { } }
class Crate<U> extends Box<Box<U>> { public constructor() : super(null) { } }
interface Fn<A, B> { function apply(A a): B; }

interface Maker {
    function <T> box(): Object;
    function <T> pair(): Object;
    function <T> crate(): Object;
    function <T> row(): Object;
    function <T> grid(): Object;
    function <T> boxes(): Object;
    function <T> lambda(): Object;
    function <T> list(T item): Object;
    function <T> set(T item): Object;
}
class PlainMaker implements Maker {
    public constructor() { }
    public function <T> box(): Object { return new Box<T>(null); }
    public function <T> pair(): Object { return new Pair<Pear, T>(); }
    public function <T> crate(): Object { return new Crate<T>(); }
    public function <T> row(): Object { return new T[2]; }
    public function <T> grid(): Object { return new T[2][2]; }
    public function <T> boxes(): Object { return new Box<T>[2]; }
    public function <T> lambda(): Object { Fn<T, T> fn = x -> x; return fn; }
    public function <T> list(T item): Object { ArrayList<T> l = new ArrayList<T>(); l.add(item); return l; }
    public function <T> set(T item): Object { HashSet<T> s = new HashSet<T>(); s.add(item); return s; }
}

function <C> cast(Object o): string {
    try { C one = (C) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
}

Maker maker = new PlainMaker();
for (int round = 0; round < 2; round++) {
    Object box = maker.box();
    print((box isClassOf Box<T>) + " " + (box isClassOf Box) + " " + cast<Box<Pear>>(box) + " " + cast<Pair<T, T>>(box));
    print(((Box<Pear>) box).takes(new Pear()) + " " + cast<Box<Pear>>(((Box<Pear>) box).again()));
    Object pair = maker.pair();
    print(cast<Pair<Pear, T>>(pair) + ", " + cast<Pair<T, Pear>>(pair));
    Object crate = maker.crate();
    print((crate isClassOf Box<Box<T>>) + " " + cast<Box<Box<Pear>>>(crate) + ", " + cast<Box<Pear>>(crate));
    Object row = maker.row();
    print((row isClassOf T[]) + " " + cast<Pear[]>(row) + " " + (maker.grid() isClassOf T[][]));
    Box<Pear>[] boxes = (Box<Pear>[]) maker.boxes();
    boxes[0] = new Box<Pear>(null);
    print((maker.boxes() isClassOf Box<T>[]) + " " + (boxes[0] == null));
    Object lambda = maker.lambda();
    print((lambda isClassOf Fn<T, T>) + " " + cast<Fn<Pear, Pear>>(lambda));
}

// Bound, the same code makes what it says.
print(cast<Box<Pear>>(maker.box<Pear>()) + ", " + cast<Box<T>>(maker.box<Pear>()));
print((maker.crate<Pear>() isClassOf Box<Box<Pear>>) + " " + (maker.row<Pear>() isClassOf Pear[]) + " "
    + (maker.lambda<Pear>() isClassOf Fn<Pear, Pear>) + " " + (maker.box<T>() isClassOf Box<T>));

print(maker.box().getClass().getName() + " " + maker.pair().getClass().getName() + " "
    + maker.box<Pear>().getClass().getName());
print(maker.row().getClass().getName() + " " + maker.boxes().getClass().getName());
Object row = maker.row();
Array::set(row, 0, new Pear());
print(Array::get(row, 0) isClassOf Pear);

Object numbers = maker.list(new Int(3));
Object back = Json::deserialize<Object>(Json::serialize(numbers));
print(back isClassOf ArrayList);
print(((HashSet<Int>) maker.set(new Int(3))).contains(new Int(3)));
