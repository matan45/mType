// MYT-752 (1): an argument of `new`.
class Num { public constructor() { } }
class Box<T> {
    public T item;
    public Box<T>? next = null;

    public constructor(T item) { this.item = item; }

    public function put(T item): void { this.item = item; }
    public function chain(Box<T> next): void { this.next = next; }
}
function nums(): Box<Num> { return new Box<Num>(new Num()); }

function <T> box(T item): Box<T> { return new Box<T>(new Num()); }

print(box<Object>(new Object()).item != null);
