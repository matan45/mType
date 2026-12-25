// MYT-752 (1): the same through an interface.
class Num { public constructor() { } }
class Box<T> {
    public T item;
    public Box<T>? next = null;

    public constructor(T item) { this.item = item; }

    public function put(T item): void { this.item = item; }
    public function chain(Box<T> next): void { this.next = next; }
}
interface Sink<T> { function take(Box<T> box): void; }
function nums(): Box<Num> { return new Box<Num>(new Num()); }

function <T> pass(Sink<T> sink): void { sink.take(nums()); }

print("not reached");
