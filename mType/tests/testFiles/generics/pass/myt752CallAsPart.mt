// MYT-752: what an expression is expected to be is not what a call inside it is
// expected to be. `Dog d = new Dog(maker.same(3));` was refused, for T is no Dog.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Collectors.mt";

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
function older(int age): Dog { return new Dog(age + 1); }
class Kennel {
    public Dog best = new Dog(maker.same(7));
    public constructor(Dog best) { this.best = best; }
    public function with(int age): Dog { return new Dog(age); }
    public static function first(int age): Dog { return new Dog(age); }
}
class Farm extends Kennel {
    public constructor() : super(new Dog(maker.same(8))) { }
    public function next(): Dog { return super.with(maker.same(9)); }
}
function made(): Dog { return new Dog(maker.same(10)); }

List<Int> numbers = new ArrayList<Int>();
numbers.add(4);
numbers.add(2);
Dog[] dogs = [new Dog(1), new Dog(2), new Dog(3)];
Dog[][] rows = [dogs, dogs];

// An argument of a constructor, a function, a method, a static method, a super call.
Dog d = new Dog(maker.same(3));
print(d.name() + " " + new Dog(numbers.stream().fold(0, (a, b) -> a + b)).name());
d = older(maker.same(4));
Farm farm = new Farm();
print(d.name() + " " + farm.with(same(5)).name() + " " + Kennel::first(maker.two(5, 6)).name());
print(farm.best.name() + " " + farm.next().name() + " " + made().name());

// An index, a size, an operand, a condition, a receiver.
d = dogs[maker.same(1)];
Dog e = rows[maker.same(1)][same(2)];
rows[same(0)][maker.same(0)] = new Dog(maker.same(11));
Dog[] empty = new Dog[maker.same(4)];
Dog f = maker.same(1) == 1 ? dogs[0] : d;
Dog g = maker.same("ab").length() > maker.same(1) ? new Dog(-maker.same(-5) + maker.same(1)) : d;
print(d.name() + " " + e.name() + " " + f.name() + " " + g.name() + " " + empty.length);

// The operand of a cast.
Animal animal = new Dog(12);
Dog cast = (Dog) maker.same(animal);
Dog awaited = (Dog) (numbers.size() > 1 ? maker.same(animal) : same(animal));
ArrayList<Int> list = (ArrayList<Int>) numbers.stream().collect(Collectors::toList<Int>());
Cat cat = (Cat) maker.convert(13, x -> anyAnimal(x));
Box<Int> boxed = (Box<Int>) maker.box(14);
print(cast.name() + " " + awaited.name() + " " + list.size() + " " + cat.name() + " " + boxed.get());
function anyAnimal(int age): Animal { return new Cat(age); }

int sum = 0;
for (int i = 0; i < 5000; i++) {
    Dog one = dogs[maker.same(i % 3)];
    Dog two = new Dog(maker.same(i));
    sum += one.age + maker.two(1, 2) + (two.age == i ? 1 : 0);
}
print(sum);
