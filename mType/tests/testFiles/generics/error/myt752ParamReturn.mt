// MYT-752 (1): a type parameter of the function being compiled is a type of its own:
// a Box of numbers is no Box<T>, whatever the call binds T to.
class Num { public constructor() { } }
class Box<T> {
    public T item;
    public Box<T>? next = null;

    public constructor(T item) { this.item = item; }

    public function put(T item): void { this.item = item; }
    public function chain(Box<T> next): void { this.next = next; }
}
function nums(): Box<Num> { return new Box<Num>(new Num()); }

function <T> wrap(T value): Box<T> { return nums(); }

print(wrap<Box<Num>>(nums()).item);
