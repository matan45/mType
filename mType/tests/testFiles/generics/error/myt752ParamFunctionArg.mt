// MYT-752 (1): an argument of a function with written type arguments.
class Num { public constructor() { } }
class Box<T> {
    public T item;
    public Box<T>? next = null;

    public constructor(T item) { this.item = item; }

    public function put(T item): void { this.item = item; }
    public function chain(Box<T> next): void { this.next = next; }
}
function nums(): Box<Num> { return new Box<Num>(new Num()); }

function <T> same(Box<T> box): Box<T> { return box; }
function <T> wrap(T item): Box<T> { return same<T>(nums()); }

print(wrap<Object>(new Object()).item != null);
