// MYT-752 (1): what a lambda returns.
class Num { public constructor() { } }
class Box<T> {
    public T item;
    public Box<T>? next = null;

    public constructor(T item) { this.item = item; }

    public function put(T item): void { this.item = item; }
    public function chain(Box<T> next): void { this.next = next; }
}
function nums(): Box<Num> { return new Box<Num>(new Num()); }
interface Maker<T> { function make(): T; }

function <T> maker(T item): Maker<Box<T>> { return () -> nums(); }

print(maker<Object>(new Object()).make().item != null);
