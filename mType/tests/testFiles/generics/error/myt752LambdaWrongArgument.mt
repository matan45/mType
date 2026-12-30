// MYT-752: the `x` is an Int, although only the lambda says what `convert` gives.
import * from "../../lib/primitives/Int.mt";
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

function bark(Dog dog): string { return dog.name(); }
print(maker.convert(new Int(1), x -> bark(x)));
