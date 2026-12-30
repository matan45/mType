// MYT-752 (1): a branch of a conditional expression.
class Num { public constructor() { } }
class Box<T> {
    public T item;
    public Box<T>? next = null;

    public constructor(T item) { this.item = item; }

    public function put(T item): void { this.item = item; }
    public function chain(Box<T> next): void { this.next = next; }
}
function nums(): Box<Num> { return new Box<Num>(new Num()); }

function <T> pick(bool first, Box<T> box): Box<T> { return first ? box : nums(); }

print(pick<Object>(false, new Box<Object>(new Object())).item != null);
