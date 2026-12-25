// MYT-752 (1): the T of the class Box is bound to the T of the function, both of that
// name. The argument was accepted and the box held a number.
class Num { public constructor() { } }
class Box<T> {
    public T item;
    public Box<T>? next = null;

    public constructor(T item) { this.item = item; }

    public function put(T item): void { this.item = item; }
    public function chain(Box<T> next): void { this.next = next; }
}
function nums(): Box<Num> { return new Box<Num>(new Num()); }

function <T> chain(Box<T> box): void { box.chain(nums()); }

chain<Object>(new Box<Object>(new Object()));
