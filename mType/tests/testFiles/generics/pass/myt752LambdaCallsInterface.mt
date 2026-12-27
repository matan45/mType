// MYT-752: the `x` of `numbers.stream().map(x -> ...)` is an Int, although
// nothing but the lambda says what `map` gives: a call of a generic method in it
// was refused.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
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

interface Repository { function <R> each(Function<Animal, R> how): List<R>; function find(int age): Animal?; }
class Animals implements Repository {
    private Animal[] all;
    public constructor(Animal[] all) { this.all = all; }
    public function <R> each(Function<Animal, R> how): List<R> {
        List<R> result = new ArrayList<R>();
        for (Animal one : this.all) { result.add(how.apply(one)); }
        return result;
    }
    public function find(int age): Animal? {
        for (Animal one : this.all) { if (one.age == age) { return one; } }
        return null;
    }
}
class Service {
    private Repository repository;
    private Maker maker;
    public constructor(Repository repository, Maker maker) { this.repository = repository; this.maker = maker; }
    public function names(): List<String> { return this.repository.each(a -> this.maker.same(a.name())); }
    public function ages(List<Int> of): Int {
        return of.stream().map(x -> this.maker.same(x)).filter(x -> this.maker.same(x) > 1).reduce(0, (a, b) -> this.maker.same(a) + b);
    }
}
function <T> same(T item): T { return item; }
function twice(Int item): Int { return item * 2; }

List<Int> numbers = new ArrayList<Int>();
for (int i = 1; i < 6; i++) { numbers.add(i); }
print(numbers.stream().map(x -> maker.same(x)).count());
print(numbers.stream().map(x -> maker.same(x)).map(x -> maker.two(1, x) + 1).joinToString(","));
print(numbers.stream().filter(x -> maker.same(x) > 2).map(x -> twice(maker.same(x))).joinToString(","));
print(numbers.stream().map(x -> new Dog(maker.same(x))).map(d -> maker.same(d).name()).joinToString(","));
print(numbers.stream().flatMap(x -> maker.same(numbers).stream()).count());
print(numbers.stream().reduce(0, (a, b) -> maker.same(a) + maker.same(b)));
print(numbers.stream().sorted((a, b) -> maker.same(b) - maker.same(a)).joinToString(","));
print(numbers.stream().map(x -> maker.box(x)).map(b -> b.get()).joinToString(","));
print(numbers.stream().map(x -> { Int y = maker.same(x); return same(y) + 1; }).collect(Collectors::toList<Int>()).size());
print(numbers.stream().anyMatch(x -> maker.same(x) == 5));
Map<String, Int> byName = new HashMap<String, Int>();
numbers.stream().forEach(x -> { byName.put(maker.same("n" + x), maker.same(x)); });
print(byName.get(maker.same("n3")));

Repository repository = new Animals([new Dog(1), new Cat(2), new Dog(3)]);
Service service = new Service(repository, maker);
print(service.names().stream().joinToString(",") + " " + service.ages(numbers));
print(repository.each(a -> maker.same(a)).size() + " " + repository.each(a -> maker.convert(a, x -> x.age)).get(1));

int found = 0;
for (int i = 0; i < 300; i++) {
    found += numbers.stream().map(x -> maker.same(x)).filter(x -> maker.same(x) > 2).count();
}
print(found);
