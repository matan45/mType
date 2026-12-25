// MYT-752 (1): the same for a plain T parameter.
class Num { public constructor() { } }
class Box<T> {
    public T item;
    public Box<T>? next = null;

    public constructor(T item) { this.item = item; }

    public function put(T item): void { this.item = item; }
    public function chain(Box<T> next): void { this.next = next; }
}
function nums(): Box<Num> { return new Box<Num>(new Num()); }

function <T> fill(Box<T> box): void { box.put(new Num()); }

fill<Object>(new Box<Object>(new Object()));
