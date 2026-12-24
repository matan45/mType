// MYT-741: compiled code and the interpreter cast alike.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/ClassCastException.mt";

class Apple { public constructor() { } }
class Pear { public constructor() { } }
class Box<T> { public T? item; public constructor(T? item) { this.item = item; } }
class Pair<K, V> { public K? key; public V? value; public constructor() { } }

function <A> isPair(Object o): bool {
    try { Pair<Pear, A> p = (Pair<Pear, A>) o; return true; } catch (ClassCastException e) { return false; }
}
function <A> weigh(Object o, Object row): int {
    Box<A> box = (Box<A>) o;
    A[] items = (A[]) row;
    A one = (A) items[0];
    return box.item == null ? items.length : items.length + 1;
}
class Cell<T> {
    public constructor() { }
    public function weigh(Object o): int { Box<T> box = (Box<T>) o; return box.item == null ? 1 : 2; }
}

Object pearApple = new Pair<Pear, Apple>();
Object pearPear = new Pair<Pear, Pear>();
Object box = new Box<Apple>(new Apple());
Object row = [new Apple(), new Apple()];
Cell<Apple> cell = new Cell<Apple>();
int hits = 0;
int misses = 0;
int weight = 0;
for (int i = 0; i < 20000; i++) {
    weight = weight + weigh<Apple>(box, row) + cell.weigh(box);
    if (i % 20 == 0) {
        if (isPair<Apple>(pearApple)) { hits++; }
        if (!isPair<Apple>(pearPear)) { misses++; }
    }
}
print(hits + " " + misses + " " + weight);
try { print(weigh<Pear>(box, row)); } catch (ClassCastException e) { print(e.getMessage()); }
try { print(new Cell<Pear>().weigh(box)); } catch (ClassCastException e) { print(e.getMessage()); }
