// MYT-752: an argument that may be null makes T a type that may be null, too:
// `Animal? found = maker.same(current)` was refused.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/functional/Function.mt";

class Animal {
    public int age;
    public constructor(int age) { this.age = age; }
    public function name(): string { return "animal" + this.age; }
}
class Dog extends Animal {
    public constructor(int age) : super(age) { }
    @Override public function name(): string { return "dog" + this.age; }
}
class Cat extends Animal {
    public constructor(int age) : super(age) { }
    @Override public function name(): string { return "cat" + this.age; }
}
class Box<T> {
    private T? item;
    public constructor(T? item) { this.item = item; }
    public function get(): T? { return this.item; }
}
interface Maker {
    function <T> same(T item): T;
    function <T> two(T first, T second): T;
    function <T> first(T[] items): T;
    function <T> box(T item): Box<T>;
    function <A, B> convert(A item, Function<A, B> how): B;
}
class Makes implements Maker {
    public constructor() { }
    public function <T> same(T item): T { return item; }
    public function <T> two(T first, T second): T { return second; }
    public function <T> first(T[] items): T { return items[0]; }
    public function <T> box(T item): Box<T> { return new Box<T>(item); }
    public function <A, B> convert(A item, Function<A, B> how): B { return how.apply(item); }
}
Maker maker = new Makes();

function <T> same(T item): T { return item; }
class Tools {
    public constructor() { }
    public function <T> last(T first, T second): T { return second; }
    public static function <T> given(T item): T { return item; }
}
function passed(Animal? current): Animal? { return maker.same(current); }

Animal? none = null;
Animal? some = new Dog(1);
print(passed(none) == null);
print(passed(some)?.name());
Animal? other = maker.two(new Dog(2), none);
print(other?.name());
other = maker.two(none, new Dog(3));
print(other?.name());
maker.same(none);
print(maker.same(none) == null);
print(same(none) == null);
print(Tools::given(some)?.name());
print(new Tools().last(new Dog(4), none) == null);
Dog? nothing = maker.same(null);
print(nothing == null);
Int? number = null;
Int? counted = maker.two(5, number);
print(counted == null);

// Checked or written out.
if (some != null) {
    Animal sure = maker.same(some);
    print(sure.name());
}
Box<Animal?> open = maker.box<Animal?>(none);
print(open.get() == null);
// The null goes nowhere: a lambda gives the result.
Dog made = maker.convert(none, x -> new Dog(6));
print(made.name());
Animal? found = maker.convert(7, x -> passed(none));
print(found == null);
