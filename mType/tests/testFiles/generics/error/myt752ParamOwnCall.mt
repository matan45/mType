// MYT-752 (1): a method of the class itself, called on `this`.
class Num { public constructor() { } }
class Box<T> {
    public T item;
    public Box<T>? next = null;

    public constructor(T item) { this.item = item; }

    public function put(T item): void { this.item = item; }
    public function chain(Box<T> next): void { this.next = next; }
}
function nums(): Box<Num> { return new Box<Num>(new Num()); }

class Shelf<T> {
    public constructor() { }

    public function place(Box<T> box): void { }
    public function fill(): void { this.place(nums()); }
}

new Shelf<Object>().fill();
