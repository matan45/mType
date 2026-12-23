// MYT-731: type arguments that satisfy their bounds.
import * from "imported/myt731Bounded.mt";
import * from "../../lib/interfaces/Comparable.mt";
import * from "../../lib/primitives/Int.mt";

interface Named { function name(): string; }
interface Titled extends Named { }
class Fig implements Named { public function name(): string { return "fig"; } }
class Figlet extends Fig { public function name(): string { return "figlet"; } }
class Kiwi implements Titled { public function name(): string { return "kiwi"; } }

class Box<T extends Named> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function label(): string { return this.item.name(); }
}
// The bound itself, a subclass, an interface over the bound, `?`.
print(new Box<Named>(new Fig()).label());
print(new Box<Figlet>(new Figlet()).label());
print(new Box<Kiwi>(new Kiwi()).label());
Box<Fig?> maybe = new Box<Fig?>(null);
print(maybe.item == null);

// A type parameter satisfies a bound through its own.
class Titles<U extends Titled> extends Box<U> { public constructor(U item) : super(item) { } }
print(new Titles<Kiwi>(new Kiwi()).label());

// A bound that names the parameter, or another one.
class Tree<T extends Tree<T>> { public T? next; public function depth(): int { return this.next == null ? 1 : 2; } }
class Leaf extends Tree<Leaf> { }
Leaf leaf = new Leaf();
leaf.next = new Leaf();
print(leaf.depth());
class Sorted<T extends Comparable<T>> { public Sorted<T>? tail; public T? head; }
Sorted<Int> sorted = new Sorted<Int>();
sorted.head = 5;
print(sorted.tail == null);
class Pair<A, B extends A> { public B? second; }
print(new Pair<Named, Fig>().second == null);

// Every type is an Object, an array too.
class Any<T extends Object> { public T? item; }
print(new Any<int[]>().item == null);

BoundedBox<BoundedFig> imported = new BoundedBox<BoundedFig>();
imported.item = new BoundedFig();
print(imported.label());
