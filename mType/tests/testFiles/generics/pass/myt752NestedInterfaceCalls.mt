// MYT-752: a call of an interface's generic method inside another one, with a
// primitive in the inner one, gave "Cannot infer type parameter(s) 'T'".
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/functional/BiFunction.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/stream/Stream.mt";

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

interface Folder { function <R> fold(R start, BiFunction<R, Int, R> how): R; }
class Folds implements Folder {
    public constructor() { }
    public function <R> fold(R start, BiFunction<R, Int, R> how): R {
        R result = start;
        for (int i = 1; i < 4; i++) { result = how.apply(result, i); }
        return result;
    }
}
function <T> same(T item): T { return item; }

print(maker.box(maker.box(1)).get()?.get());
print(maker.same(maker.box(2)).get());
print(maker.box(maker.box("a")).get()?.get());
print(maker.two(maker.box(1), maker.box(3)).get());
print(same(maker.box(4)).get());
print(maker.box(maker.box(new Dog(5))).get()?.get()?.name());
print(maker.box(maker.same(6)).get());

Folder folder = new Folds();
print(folder.fold(maker.box(0), (a, i) -> maker.box(i)).get());
print(folder.fold(0, (a, i) -> a + maker.same(i)));
List<Int> numbers = new ArrayList<Int>();
numbers.add(4);
numbers.add(2);
print(numbers.stream().fold(maker.box(0), (a, b) -> maker.box(b)).get());
Box<Box<Int>> nested = maker.box(maker.box(7));
print(nested.get()?.get());

// The box of an int fits a Box<Int>, also when it was an Object in between.
Object any = maker.box(8);
print(((Box<Int>) any).get());
print(maker.box(9).get() == 9);
print(maker.convert(1, x -> maker.box(x)).get() == 1);

int sum = 0;
for (int i = 0; i < 5000; i++) {
    if (maker.box(maker.box(i)).get() isClassOf Box<Int>) { sum++; }
    if (maker.box(i).get() == i) { sum++; }
}
print(sum);
