// MYT-743: the same through a generic class of T.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Cell<T> {
    public T v;
    public constructor(T v) { this.v = v; }
}
function <T> pair(Cell<T> a, Cell<T> b): void { }

pair(new Cell<Int>(new Int(1)), new Cell<String>(new String("a")));
