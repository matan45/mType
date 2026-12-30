// MYT-752 (1): a method of the parent, whose T is the T of the subclass.
class Num { public constructor() { } }
class Box<T> {
    public T item;
    public Box<T>? next = null;

    public constructor(T item) { this.item = item; }

    public function put(T item): void { this.item = item; }
    public function chain(Box<T> next): void { this.next = next; }
}
function nums(): Box<Num> { return new Box<Num>(new Num()); }

class Crate<T> extends Box<T> {
    public constructor(T item) : super(item) { }

    public function fill(): void { super.chain(nums()); }
}

new Crate<Object>(new Object()).fill();
