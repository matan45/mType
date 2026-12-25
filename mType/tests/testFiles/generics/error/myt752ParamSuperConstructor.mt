// MYT-752 (1): an argument of `super(...)`.
class Num { public constructor() { } }
class Box<T> {
    public T item;
    public Box<T>? next = null;

    public constructor(T item) { this.item = item; }

    public function put(T item): void { this.item = item; }
    public function chain(Box<T> next): void { this.next = next; }
}
function nums(): Box<Num> { return new Box<Num>(new Num()); }
class Pack<T> {
    public constructor(Box<T> box) { }
}

class Crate<T> extends Pack<T> {
    public constructor() : super(nums()) { }
}

new Crate<Object>();
