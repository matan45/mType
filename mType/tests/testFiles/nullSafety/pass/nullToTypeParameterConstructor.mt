// MYT-749: null for a constructor parameter of type T, in code where T is open,
// is taken as a method takes it.
import * from "../../lib/primitives/Int.mt";

class Box<T> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function set(T item): void { this.item = item; }
}

class Maker<T> {
    public constructor() { }
    public function empty(): Box<T> { return new Box<T>(null); }
    public function cleared(T first): Box<T> {
        Box<T> b = new Box<T>(first);
        b.set(null);
        return b;
    }
}

print(new Maker<Int?>().empty().item == null);
print(new Maker<Int?>().cleared(new Int(1)).item == null);

// Expected output:
// true
// true
