// MYT-612: the library side of the consumer tests in
// LibraryTestSuite_FormatV16.cpp. Class metadata recorded "object" for every
// class-typed member (fields, method returns and parameters, interface
// methods), so code compiled against the .mtcLib got no class checks on them.
class Box {
    public int value;
    public constructor(int v) { this.value = v; }
}

class Tag {
    public constructor() {}
}

class Holder {
    public int count;
    public Box sure;
    public Box? maybe;
    public Box[] many;
    public constructor() {
        this.count = 1;
        this.sure = new Box(1);
        this.maybe = null;
        this.many = [new Box(2)];
    }
    public function get(): Box { return this.sure; }
    public function find(int v): Box? {
        if (v > 0) { return this.sure; }
        return null;
    }
    public function put(Box b): void { this.sure = b; }
    public function putMaybe(Box? b): void { this.maybe = b; }
    public static function make(): Box { return new Box(3); }
    public static function wrap(Box b): Box { return b; }
}

class Cell<T> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function get(): T { return this.item; }
}

interface Source {
    function next(): Box?;
    function take(Box b): int;
    // MYT-581: an arity overload survives .mtc and .mtcLib packaging.
    function take(Box b, int weight): int;
}

// MYT-631 (.mtc v18): class metadata records which methods of a value class
// change `this`. Code compiled against the stubs writes the receiver of
// `bump` back and leaves the receiver of `peek` alone.
value class Tally {
    public int n;
    public constructor(int n) { this.n = n; }
    public function bump(): void { this.n = this.n + 1; }
    public function peek(): int { return this.n; }
}

Holder h = new Holder();
print(h.get().value + h.count);

// Expected output:
// 2
