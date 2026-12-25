// A for-each over a source typed Object or by a type parameter (an element of
// an Object[] or a T[], a toArray() that returns Object) finds out at run time
// what it has. Anything that is neither an array nor an Iterable is a
// ClassCastException, and an iterator() that returns null a
// NullPointerException, in interpreted and compiled code.
import * from "../../lib/exceptions/ClassCastException.mt";
import * from "../../lib/exceptions/NullPointerException.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";

interface Task { function go(): int; }
interface Loop { function run(): string; }
class Dog { public constructor() {} }
// Has an iterator(), but does not say that it is an Iterable.
class Lookalike {
    public constructor() {}
    public function iterator(): Int { return new Int(1); }
}
value class Range implements Iterable<Int> {
    int n;
    constructor(int n) { this.n = n; }
    public function iterator(): Iterator<Int> {
        ArrayList<Int> all = new ArrayList<Int>();
        for (int i = 0; i < this.n; i++) { all.add(new Int(i)); }
        return all.iterator();
    }
    public function toArray(): Int[] { return new Int[0]; }
}
// Its iterator is an unassigned field.
class NoIterator implements Iterable<Int> {
    Iterator<Int> it;
    public constructor() {}
    public function iterator(): Iterator<Int> { return this.it; }
    public function toArray(): Int[] { return new Int[0]; }
}
class Bag {
    Object content;
    public constructor(Object content) { this.content = content; }
    public function toArray(): Object { return this.content; }
}

function overElement(Object[] sources): string {
    string seen = "";
    for (Object item : sources[0]) { seen = seen + " " + item; }
    return "seen" + seen;
}
function <T> overElementOf(T[] sources): string {
    string seen = "";
    for (Object item : sources[0]) { seen = seen + " " + item; }
    return "seen" + seen;
}
function overBag(Bag bag): string {
    string seen = "";
    for (Object item : bag.toArray()) { seen = seen + " " + item; }
    return "seen" + seen;
}
function rowsOf(Object[] sources): string {
    int rows = 0;
    int cells = 0;
    for (Object row : sources[0]) { rows = rows + 1; cells = cells + row.length; }
    return rows + " rows, " + cells + " cells";
}
function overIterable(Iterable<Int> source): string {
    int n = 0;
    for (Int item : source) { n = n + item; }
    return "sum " + n;
}

function caught(Loop loop): string {
    try {
        return loop.run();
    } catch (ClassCastException e) {
        return "ClassCastException: " + e.getMessage();
    } catch (NullPointerException e) {
        return "NullPointerException: " + e.getMessage();
    }
}
function show(string name, Loop loop): void {
    string first = caught(loop);
    int same = 0;
    for (int i = 0; i < 1500; i++) { if (caught(loop) == first) { same = same + 1; } }
    print(name + " " + same + " " + first);
}
function one(Object source): Object[] { Object[] all = new Object[1]; all[0] = source; return all; }

ArrayList<Int> list = new ArrayList<Int>();
list.add(new Int(4));
list.add(new Int(5));
Int[] boxes = [new Int(6), new Int(7)];
Object boxedArray = boxes;
Dog[] dogs = [new Dog()];
show("array", () -> overElement(one(boxes)));
show("array of int", () -> overElement(one(new int[3])));
show("list", () -> overElement(one(list)));
show("value class", () -> overElement(one(new Range(3))));
show("grid", () -> rowsOf(one(new int[3][2])));
show("number", () -> overElement(one(new Int(1))));
show("object", () -> overElement(one(new Dog())));
show("lookalike", () -> overElement(one(new Lookalike())));
show("lambda", () -> { Task task = () -> 1; return overElement(one(task)); });
show("element of a T[]", () -> overElementOf<Dog>(dogs));
show("element of a T[], a list", () -> overElementOf<ArrayList<Int>>([list]));
show("toArray()", () -> overBag(new Bag(new String("abc"))));
show("toArray(), an array", () -> overBag(new Bag(boxedArray)));
show("no iterator", () -> overIterable(new NoIterator()));
show("no iterator, untyped", () -> overElement(one(new NoIterator())));
show("an iterator", () -> overIterable(list));
NoIterator none = new NoIterator();
try { for (Int item : none) { print("not reached"); } }
catch (NullPointerException e) { print(e.getMessage()); }
