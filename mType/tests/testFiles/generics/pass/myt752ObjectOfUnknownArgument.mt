// MYT-752: `new Box<T>()` in a generic method called with nothing but a lambda
// to say what T is makes a box of nobody knows what. It used to record the name
// T, so a class of that name was taken for it, and getClass() and JSON looked for
// such a class.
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

interface Same<T> { function of(T one): T; }
interface Maker {
    function <T> box(Same<T> same): Object;
    function <T> pair(Same<T> same): Object;
    function <T> crate(Same<T> same): Object;
    function <T> row(Same<T> same): Object;
    function <T> grid(Same<T> same): Object;
    function <T> boxes(Same<T> same): Object;
    function <T> lambda(Same<T> same): Object;
    function <T> list(Object item, Same<T> same): Object;
    function <T> set(Object item, Same<T> same): Object;
}
class PlainMaker implements Maker {
    public constructor() { }
    public function <T> box(Same<T> same): Object { return new Box<T>(null); }
    public function <T> pair(Same<T> same): Object { return new Pair<Pear, T>(); }
    public function <T> crate(Same<T> same): Object { return new Crate<T>(); }
    public function <T> row(Same<T> same): Object { return new T[2]; }
    public function <T> grid(Same<T> same): Object { return new T[2][2]; }
    public function <T> boxes(Same<T> same): Object { return new Box<T>[2]; }
    public function <T> lambda(Same<T> same): Object { Fn<T, T> fn = x -> x; return fn; }
    public function <T> list(Object item, Same<T> same): Object { ArrayList<T> l = new ArrayList<T>(); l.add((T) item); return l; }
    public function <T> set(Object item, Same<T> same): Object { HashSet<T> s = new HashSet<T>(); s.add((T) item); return s; }
}

function <C> cast(Object o): string {
    try { C one = (C) o; return "yes"; } catch (ClassCastException e) { return e.getMessage(); }
}

Maker maker = new PlainMaker();
for (int round = 0; round < 2; round++) {
    Object box = maker.box(x -> x);
    print((box isClassOf Box<T>) + " " + (box isClassOf Box) + " " + cast<Box<Pear>>(box) + " " + cast<Pair<T, T>>(box));
    print(((Box<Pear>) box).takes(new Pear()) + " " + cast<Box<Pear>>(((Box<Pear>) box).again()));
    Object pair = maker.pair(x -> x);
    print(cast<Pair<Pear, T>>(pair) + ", " + cast<Pair<T, Pear>>(pair));
    Object crate = maker.crate(x -> x);
    print((crate isClassOf Box<Box<T>>) + " " + cast<Box<Box<Pear>>>(crate) + ", " + cast<Box<Pear>>(crate));
    Object row = maker.row(x -> x);
    print((row isClassOf T[]) + " " + cast<Pear[]>(row) + " " + (maker.grid(x -> x) isClassOf T[][]));
    Box<Pear>[] boxes = (Box<Pear>[]) maker.boxes(x -> x);
    boxes[0] = new Box<Pear>(null);
    print((maker.boxes(x -> x) isClassOf Box<T>[]) + " " + (boxes[0] == null));
    Object lambda = maker.lambda(x -> x);
    print((lambda isClassOf Fn<T, T>) + " " + cast<Fn<Pear, Pear>>(lambda));
}

// Bound, the same code makes what it says.
print(cast<Box<Pear>>(maker.box<Pear>(x -> x)) + ", " + cast<Box<T>>(maker.box<Pear>(x -> x)));
print((maker.crate<Pear>(x -> x) isClassOf Box<Box<Pear>>) + " " + (maker.row<Pear>(x -> x) isClassOf Pear[]) + " "
    + (maker.lambda<Pear>(x -> x) isClassOf Fn<Pear, Pear>) + " " + (maker.box<T>(x -> x) isClassOf Box<T>));

print(maker.box(x -> x).getClass().getName() + " " + maker.pair(x -> x).getClass().getName() + " "
    + maker.box<Pear>(x -> x).getClass().getName());
print(maker.row(x -> x).getClass().getName() + " " + maker.boxes(x -> x).getClass().getName());
Object row = maker.row(x -> x);
Array::set(row, 0, new Pear());
print(Array::get(row, 0) isClassOf Pear);

Object numbers = maker.list(new Int(3), x -> x);
Object back = Json::deserialize<Object>(Json::serialize(numbers));
print(back isClassOf ArrayList);
print(((HashSet<Int>) maker.set(new Int(3), x -> x)).contains(new Int(3)));
