import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/interfaces/Comparable.mt";

// What a type parameter's receiver may call: the methods of any of its bounds
// (also inherited ones, and those of a bound that is a type parameter), and
// the methods of Object.
interface Named { function name(): string; }
interface Titled extends Named { function title(): string; }
interface Sized { function size(): int; }

class Base { public function kind(): string { return "base"; } }
class Item extends Base implements Titled, Sized {
    public function name(): string { return "item"; }
    public function title(): string { return "Mr"; }
    public function size(): int { return 4; }
    public function toString(): string { return "Item!"; }
}

class Both<Elem extends Titled, Elem extends Sized> {
    private Elem value;
    constructor(Elem value) { this.value = value; }
    public function show(): string {
        return this.value.title() + " " + this.value.name() + " " + this.value.size();
    }
}

class Chain<First extends Item, Second extends First> {
    private Second value;
    constructor(Second value) { this.value = value; }
    public function show(): string { return this.value.kind() + " " + this.value.name(); }
}

class Any<T> {
    private T value;
    constructor(T value) { this.value = value; }
    public function show(): string {
        return this.value.toString() + " " + this.value.equals(this.value) + " " + this.value.getClass().getName();
    }
    public function <Other extends Sized> sizeOf(Other other): int { return other.size(); }
}

function <Key extends Comparable<Key>> larger(Key a, Key b): Key {
    if (a.compareTo(b) > 0) { return a; }
    return b;
}

function <Num extends Int> plusOne(Num n): int { return n.getValue() + 1; }

print(new Both<Item, Item>(new Item()).show());
print(new Chain<Item, Item>(new Item()).show());
print(new Any<Item>(new Item()).show());
print(new Any<Int>(new Int(5)).show());
print(new Any<Int>(new Int(5)).sizeOf<Item>(new Item()));
print(larger<Int>(new Int(3), new Int(8)).getValue());
print(larger<String>(new String("b"), new String("a")).getValue());
print(plusOne<Int>(new Int(1)));
