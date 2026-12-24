// MYT-741: a cast to a type that names a type parameter reads the parameter's
// binding, as isClassOf does. One open argument used to drop the comparison
// of all of them, and a cast to A[] always failed.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/ClassCastException.mt";

class Apple { public constructor() { } }
class Pear { public constructor() { } }
class Box<T> { public T? item; public constructor(T? item) { this.item = item; } }
class Pair<K, V> { public K? key; public V? value; public constructor() { } }
interface Holder<T> { function held(): T; }
class PearPair<V> extends Pair<Pear, V> { public constructor() : super() { } }
class AppleHolder implements Holder<Apple> {
    public constructor() { }
    public function held(): Apple { return new Apple(); }
}

function outcome(bool is, bool cast): string { return is == cast ? (cast ? "yes" : "no") : "isClassOf " + is + ", cast " + cast; }

function <A> toPair(Object o): string {
    try { Pair<Pear, A> p = (Pair<Pear, A>) o; return outcome(o isClassOf Pair<Pear, A>, true); }
    catch (ClassCastException e) { return outcome(o isClassOf Pair<Pear, A>, false); }
}
function <A> toBox(Object o): string {
    try { Box<A> b = (Box<A>) o; return outcome(o isClassOf Box<A>, true); }
    catch (ClassCastException e) { return outcome(o isClassOf Box<A>, false); }
}
function <A> toNested(Object o): string {
    try { Pair<Pear, Box<A>> p = (Pair<Pear, Box<A>>) o; return outcome(o isClassOf Pair<Pear, Box<A>>, true); }
    catch (ClassCastException e) { return outcome(o isClassOf Pair<Pear, Box<A>>, false); }
}
function <A> toHolder(Object o): string {
    try { Holder<A> h = (Holder<A>) o; return outcome(o isClassOf Holder<A>, true); }
    catch (ClassCastException e) { return outcome(o isClassOf Holder<A>, false); }
}
function <A> toRow(Object o): string {
    try { A[] row = (A[]) o; return outcome(o isClassOf A[], true) + row.length; }
    catch (ClassCastException e) { return outcome(o isClassOf A[], false); }
}
function <A> toGrid(Object o): string {
    try { A[][] grid = (A[][]) o; return outcome(o isClassOf A[][], true) + grid.length; }
    catch (ClassCastException e) { return outcome(o isClassOf A[][], false); }
}
function <A> toBoxes(Object o): string {
    try { Box<A>[] row = (Box<A>[]) o; return outcome(o isClassOf Box<A>[], true) + row.length; }
    catch (ClassCastException e) { return outcome(o isClassOf Box<A>[], false); }
}

Object pearApple = new Pair<Pear, Apple>();
Object applePear = new Pair<Apple, Pear>();
Object appleApple = new Pair<Apple, Apple>();
print("function " + toPair<Apple>(pearApple) + " " + toPair<Pear>(pearApple) + " " + toPair<Apple>(appleApple)
    + " " + toPair<Pear>(applePear));
print("subclass " + toPair<Apple>(new PearPair<Apple>()) + " " + toPair<Apple>(new PearPair<Pear>()));
print("alone " + toBox<Apple>(new Box<Apple>(null)) + " " + toBox<Apple>(new Box<Pear>(null)));
print("nested " + toNested<Apple>(new Pair<Pear, Box<Apple>>()) + " " + toNested<Apple>(new Pair<Pear, Box<Pear>>())
    + " " + toNested<Apple>(new Pair<Apple, Box<Apple>>()));
print("interface " + toHolder<Apple>(new AppleHolder()) + " " + toHolder<Pear>(new AppleHolder()));
print("row " + toRow<Apple>(new Apple[2]) + " " + toRow<Pear>(new Apple[2]) + " " + toRow<Box<Apple>>(new Box<Apple>[3])
    + " " + toRow<Apple>(new Apple()));
print("grid " + toGrid<Apple>(new Apple[2][1]) + " " + toGrid<Pear>(new Apple[2][1]) + " " + toGrid<Apple>(new Apple[2]));
print("boxes " + toBoxes<Apple>(new Box<Apple>[4]) + " " + toBoxes<Pear>(new Box<Apple>[4]));

class Tool {
    public constructor() { }
    public function <A> method(Object o): string {
        try { Pair<Pear, A> p = (Pair<Pear, A>) o; return "yes"; } catch (ClassCastException e) { return "no"; }
    }
    public static function <A> fixed(Object o): string {
        try { Pair<Pear, A> p = (Pair<Pear, A>) o; return "yes"; } catch (ClassCastException e) { return "no"; }
    }
}
interface Test { function run(Object o): string; }

// The class's own parameter: in a constructor, a method, a lambda, and in a
// subclass that names it differently or fixes it.
class Cell<T> {
    public string made;
    public constructor(Object o) {
        this.made = "no";
        try { Box<T> b = (Box<T>) o; this.made = "yes"; } catch (ClassCastException e) { }
    }
    public function check(Object o): string {
        try { Pair<Pear, T> p = (Pair<Pear, T>) o; return "yes"; } catch (ClassCastException e) { return "no"; }
    }
    public function test(): Test {
        return o -> { try { T[] row = (T[]) o; return "yes"; } catch (ClassCastException e) { return "no"; } };
    }
}
class AppleCell extends Cell<Apple> { public constructor(Object o) : super(o) { } }
class Renamed<X, U> extends Cell<U> { public constructor(Object o) : super(o) { } }

Tool tool = new Tool();
print("method " + tool.method<Apple>(pearApple) + " " + tool.method<Apple>(appleApple));
print("static " + Tool::fixed<Apple>(pearApple) + " " + Tool::fixed<Pear>(pearApple));
function show(Cell<Apple> cell): void {
    print("class " + cell.made + " " + cell.check(pearApple) + " " + cell.check(new Pair<Pear, Pear>())
        + " " + cell.test().run(new Apple[1]) + " " + cell.test().run(new Pear[1]));
}
show(new Cell<Apple>(new Box<Apple>(null)));
show(new AppleCell(new Box<Apple>(null)));
show(new Renamed<Pear, Apple>(new Box<Apple>(null)));
print("constructor " + new Cell<Pear>(new Box<Apple>(null)).made + " " + new AppleCell(new Box<Pear>(null)).made);

function <A> firstOf(Object o, A like): string { Box<A> b = (Box<A>) o; return b.item == null ? "empty" : "full"; }
print("inferred " + firstOf(new Box<Apple>(null), new Apple()));
try { print(firstOf(new Box<Apple>(null), new Pear())); } catch (ClassCastException e) { print(e.getMessage()); }
try { toRowOrThrow<Pear>(new Apple[2]); } catch (ClassCastException e) { print(e.getMessage()); }
function <A> toRowOrThrow(Object o): void { A[] row = (A[]) o; }
