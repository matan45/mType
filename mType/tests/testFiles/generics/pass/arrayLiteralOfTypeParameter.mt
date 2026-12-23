// An array literal of T values is an array of what T stands for, as `new T[n]`
// is. It was an `Object[]`, so `isClassOf Apple[]` was false for it.
import * from "../../lib/primitives/Int.mt";

class Apple { public constructor() { } }
class Red extends Apple { public constructor() : super() { } }
class Pear { public constructor() { } }
class Box<T> { public T item; public constructor(T item) { this.item = item; } }
interface Make { function run(): Object; }

class Shelf<T> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function declared(): Object { T[] a = [this.item, null]; return a; }
    public function plain(): Object { return [this.item, this.item]; }
    public function grid(): Object { T[][] a = [[this.item], new T[2]]; return a; }
    public function boxes(): Object { Box<T>[] a = [new Box<T>(this.item)]; return a; }
    public function later(): Object { Make m = () -> [this.item]; return m.run(); }
    public function wide(): Object { Object[] a = [this.item]; return a; }
    public function mixed(Pear p): Object { return [this.item, p]; }
    // A row that exists already may be an Object[]: the outer array takes it.
    public function row(T[] r): Object { T[][] a = [r]; return a; }
    public function changed(T next): bool { T[] a = [this.item]; a[0] = next; return a[0] == next; }
}
class Rack<K, V> extends Shelf<V> { public constructor(V v) : super(v) { } }

function <T> listed(T value): Object { return [value]; }

function kinds(Object o): string {
    return (o isClassOf Apple[]) + " " + (o isClassOf Pear[]) + " " + (o isClassOf Object[]);
}

Shelf<Apple> shelf = new Shelf<Apple>(new Red());
print("declared " + kinds(shelf.declared()));
print("plain " + kinds(shelf.plain()));
print("grid " + (shelf.grid() isClassOf Apple[][]) + " " + (shelf.grid() isClassOf Pear[][]));
print("boxes " + (shelf.boxes() isClassOf Box<Apple>[]) + " " + (shelf.boxes() isClassOf Box<Pear>[]));
print("later " + kinds(shelf.later()));
print("wide " + kinds(shelf.wide()));
print("mixed " + kinds(shelf.mixed(new Pear())));
print("row " + (shelf.row([new Apple()]) isClassOf Object[]));
print("changed " + shelf.changed(new Apple()));
print("inherited " + kinds(new Rack<Pear, Apple>(new Apple()).plain()));
print("function " + kinds(listed<Apple>(new Apple())) + ", " + kinds(listed<Pear>(new Pear())));
print("Int " + (listed<Int>(new Int(3)) isClassOf Int[]));
Apple[] back = (Apple[]) shelf.plain();
print("cast " + back.length);

int right = 0;
for (int i = 0; i < 3000; i++) {
    if (listed<Apple>(new Apple()) isClassOf Apple[]) { right++; }
    if (listed<Pear>(new Pear()) isClassOf Apple[]) { right--; }
}
print("loop " + right);
