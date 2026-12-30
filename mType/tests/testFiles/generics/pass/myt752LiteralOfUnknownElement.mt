// MYT-752: an array literal whose first element has no known type counted as an
// int[], so the T of `first` was an int.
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

function <T> firstOf(T[] items): T { return items[0]; }

print(maker.first([maker.convert(new Int(1), x -> new Dog(x)), new Dog(2)]).name());
print(maker.first([maker.convert(new Dog(3), x -> x.name()), new String("t")]));
print(maker.first([maker.convert(4, x -> x + 1), 6]));
print(maker.first([new Dog(5), maker.convert(6, x -> new Dog(x))]).name());
Dog known = maker.first([maker.convert(7, x -> new Dog(x))]);
print(known.name());
Dog alone = firstOf([maker.convert(8, x -> new Dog(x))]);
print(alone.name());
Object[] mixed = [maker.convert(9, x -> "s" + x), maker.convert(9, x -> new Dog(x))];
print(mixed.length + " " + mixed[0]);
