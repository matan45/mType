// MYT-744: the T of the caller is not the T of the receiver's class: an argument typed by a type parameter.
import * from "../../lib/primitives/Int.mt";

class Box<T> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function set(T item): void { this.item = item; }
    public function <W> with(W w): Box<W> { return new Box<W>(w); }
    public function <W> same(W w): W { return w; }
    public function <W> maybe(W w): W? { return w; }
}
class Use<T> {
    public function f(Box<Int> box, T t): void {
        box.set(t);
    }
}

print("unreachable");
