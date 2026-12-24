// MYT-744: the T of the caller is not the T of the receiver's class: a method of the parent, whose T is Int.
import * from "../../lib/primitives/Int.mt";

class Box<T> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function set(T item): void { this.item = item; }
    public function <W> with(W w): Box<W> { return new Box<W>(w); }
    public function <W> same(W w): W { return w; }
    public function <W> maybe(W w): W? { return w; }
}
class Child<T> extends Box<Int> {
    public constructor(Int item) : super(item) { }
    public function f(T t): void {
        this.set(t);
    }
}

print("unreachable");
