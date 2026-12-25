// MYT-752: a generic method of a class takes its type arguments from the
// arguments and from what the call is used for, as a function does.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Animal { public constructor() { } public function name(): string { return "animal"; } }
class Dog extends Animal { public constructor() : super() { } @Override public function name(): string { return "dog"; } }
class Cat extends Animal { public constructor() : super() { } @Override public function name(): string { return "cat"; } }
class Box<T> {
    public T? item;
    public constructor(T? item) { this.item = item; }
    public function kind(): string {
        return this isClassOf Box<Int> ? "Int" : this isClassOf Box<String> ? "String" :
               this isClassOf Box<Animal> ? "Animal" : this isClassOf Box<Dog> ? "Dog" : "?";
    }
}
class Pair<A, B> {
    public A first;
    public B second;
    public constructor(A first, B second) { this.first = first; this.second = second; }
    public function kind(): string {
        return this isClassOf Pair<Int, String> ? "Int String" : this isClassOf Pair<String, Int> ? "String Int" : "?";
    }
}

class Maker<E> {
    protected E own;
    public constructor(E own) { this.own = own; }
    public function <T> box(T item): Box<T> { return new Box<T>(item); }
    public function <T> empty(): Box<T> { return new Box<T>(null); }
    public function <T> larger(T left, T right): T { return right; }
    public function <T> with(T other): Pair<E, T> { return new Pair<E, T>(this.own, other); }
    public function <T> unbox(Box<T> box, T other): T { T? item = box.item; return item != null ? item : other; }
    public function <T> none(): T? { return null; }
    public function <T> same(T one): T { return one; }
    // Without a receiver, and with one of its own type parameters.
    public function bare(): Box<E> { return box(this.own); }
    public function bareWritten(): Box<Int> { return box<Int>(new Int(1)); }
    public function onThis(): Box<E> { return this.box(this.own); }
    public function bareEmpty(): Box<E> { return empty(); }
}
class Texts extends Maker<String> {
    public constructor() : super(new String("own")) { }
    public function inherited(): Box<Int> { return box(new Int(2)); }
}

Maker<Int> maker = new Maker<Int>(new Int(7));
print(maker.box(new String("a")).kind());
print(maker.larger(new Dog(), new Cat()).name());
print(maker.with(new String("b")).kind() + " " + new Texts().with(new Int(3)).kind());
print(maker.unbox(new Box<Animal>(null), new Dog()).name());
Box<Animal> animals = maker.empty();
print(animals.kind());
animals = maker.empty();
print(animals.kind());
Int? number = maker.none();
print(number == null);
print(maker.bare().kind() + " " + maker.bareWritten().kind() + " " + maker.onThis().kind() + " " + maker.bareEmpty().kind());
Texts texts = new Texts();
print(texts.bare().kind() + " " + texts.inherited().kind() + " " + texts.onThis().kind() + " " + texts.bareEmpty().kind());

// Primitives: a T alone can be one, a class takes its box.
int five = maker.same(5);
Int boxed = maker.same(6);
Box<Int> six = maker.box(6);
print(five + boxed.getValue());
print(six.kind());
class Holder {
    public Int number;
    public Box<Int> box;
    public constructor(Maker<Int> maker) { this.number = maker.same(8); this.box = maker.box(9); }
}
Holder holder = new Holder(maker);
holder.number = maker.same(10);
Int[] numbers = [new Int(0)];
numbers[0] = maker.same(11);
Int? item = holder.box.item;
print(holder.number.getValue() + numbers[0].getValue() + (item != null ? item.getValue() : 0));

// In generic code, where the receiver's T is not the method's, and hot.
function <T> kindOf(Maker<T> maker, T item): string { return maker.box(item).kind(); }
function <T> paired(Maker<T> maker): Pair<T, Int> { return maker.with(new Int(4)); }
print(kindOf(maker, new Int(1)) + " " + kindOf(new Texts(), new String("c")) + " " + paired(new Texts()).kind());
int found = 0;
for (int i = 0; i < 5000; i++) {
    if (maker.box(new Int(i)) isClassOf Box<Int>) { found += maker.larger(1, 2); }
}
print(found);
