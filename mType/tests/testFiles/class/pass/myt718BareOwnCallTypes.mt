// MYT-718: a bare call of the class's own method has the method's type, as
// `this.m()` has. It had none: an int result was stored in a float variable as
// an int, and members and overloads of the result were chosen at run time.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Node {
    public int value;
    public constructor(int value) { this.value = value; }
    public function next(): Node { return new Node(this.value + 1); }
}

class Box<T> {
    private T item;
    public constructor(T item) { this.item = item; }
    public function get(): T { return this.item; }
    private function self(): Box<T> { return this; }
    public function again(): T { return self().get(); }
    public function stored(): T { T kept = get(); return kept; }
}

class Own {
    private int calls = 0;
    public constructor() { float half = three(); print(half / 2); }

    public function three(): int { this.calls++; return 3; }
    public function node(): Node { return new Node(7); }
    public function maybe(bool found): Node? { if (found) { return new Node(1); } return null; }
    public function items(): int[] { return [4, 5, 6]; }
    public function pick(int n): string { return "int"; }
    public function pick(string s): int { return 42; }
    public function <T> echo(T value): T { return value; }
    private function name(): string { return "own"; }

    public function show(string s): string { return "string " + s; }
    public function show(int n): string { return "int " + n; }
    public function show(float f): string { return "float " + f; }

    public function run(): void {
        float f = three();
        print(f / 2);
        print(three() / 2);
        print(node().next().value);
        Node? found = maybe(true);
        if (found != null) { print(found.value); }
        print(maybe(false) == null);
        print(items().length + items()[1]);
        for (int item : items()) { print(item); }
        string text = pick(1);
        int number = pick("s");
        print(text + number);
        print(show(three()));
        print(show(name()));
        print(show(pick("s")));
        Int boxed = echo<Int>(new Int(9));
        print(boxed.getValue());
        print(this.calls);
    }
}

new Own().run();
print(new Box<String>(new String("b")).again().getValue());
print(new Box<Int>(new Int(8)).stored().getValue());

int total = 0;
class Hot {
    private int base = 1;
    public constructor() {}
    private function step(int i): int { return this.base + i % 3; }
    private function ratio(int i): float { return i / 2.0; }
    public function sum(int n): float {
        float result = 0.0;
        for (int i = 0; i < n; i++) { float s = step(i); result = result + s / 2 + ratio(i); }
        return result;
    }
}
print(new Hot().sum(5000));
