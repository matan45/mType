// MYT-752: an Object takes what a call gives, also an int: the T is the box of
// it then. An expected Object never makes a call fail.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/interfaces/Comparable.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/collections/ArrayList.mt";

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

interface Source { function get(): Object; }
class Holder {
    public Object held;
    public constructor(Object held) { this.held = held; }
    public function show(Object value): string { return "" + value; }
}
function <T> same(T item): T { return item; }
function given(): Object { return maker.same(1); }
function shown(Object value): string { return "" + value; }

Object one = maker.same(2);
print(one);
one = same("a");
print(one);
Holder holder = new Holder(maker.same(3));
print(holder.held);
holder.held = maker.same(1.5);
print(holder.held);
Object[] slots = new Object[2];
slots[0] = maker.same(4);
slots[1] = maker.same("b");
print(slots[0] + " " + slots[1]);
Object[] literal = [maker.same(5), new Dog(1), same("c")];
print(literal[0] + " " + literal.length);
print(given() + " " + shown(maker.same(6)) + " " + holder.show(same(7)));
Source source = () -> maker.same(8);
print(source.get());
List<Object> list = new ArrayList<Object>();
list.add(maker.same(9));
print(list.get(0));
Object chosen = list.size() == 1 ? maker.same(10) : maker.same("d");
print(chosen isClassOf Int);
// What a lambda gives, too, and one that is nested.
Object converted = maker.convert(maker.same(new Dog(11)), x -> x.age);
print(converted);
Object nested = maker.box(maker.same(12));
print(nested != null);
Object dog = maker.same(new Dog(13));
print(((Dog) dog).name());
Comparable<Int> comparable = maker.same(14);
print(comparable.compareTo(14));
