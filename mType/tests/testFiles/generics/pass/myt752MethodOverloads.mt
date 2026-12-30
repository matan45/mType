// MYT-752: with several methods of the name, the arguments choose the method
// first and its type arguments then. The call used to have to write them.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Animal { public constructor() { } public function name(): string { return "animal"; } }
class Dog extends Animal { public constructor() : super() { } @Override public function name(): string { return "dog"; } }
class Box<T> {
    public T? item;
    public constructor(T? item) { this.item = item; }
    public function kind(): string {
        return this isClassOf Box<Int> ? "Int" : this isClassOf Box<Animal> ? "Animal" : this isClassOf Box<Dog> ? "Dog" : "?";
    }
}

class Maker {
    public constructor() { }
    public function <T> same(T one): T { return one; }
    public function <T> same(T one, T other): T { return other; }
    public function <T> of(T item): string { return "item " + new Box<T>(item).kind(); }
    public function <T> of(T[] items): string { return "array " + new Box<T>(items[0]).kind(); }
    public function <T> of(int copies, T item): string { return copies + " of " + new Box<T>(item).kind(); }
    public function <T> of(): Box<T> { return new Box<T>(null); }
    public function <T> held(int copies, Box<T> box): string { return copies + " boxes " + box.kind(); }
    public function <T> held(string label, Box<T> box): string { return label + " box " + box.kind(); }
    // One that is not generic comes first.
    public function of(String text): string { return "text " + text; }
}

Maker maker = new Maker();
print(maker.same(new Int(1)).getValue() + maker.same(new Int(1), new Int(2)).getValue());
Dog[] dogs = [new Dog()];
print(maker.of(new Dog()) + ", " + maker.of(dogs) + ", " + maker.of([new Dog()]));
print(maker.of(3, new Dog()) + ", " + maker.of(new String("a")));
print(maker.held(2, new Box<Animal>(null)) + ", " + maker.held("a", new Box<Int>(null)));
Box<Int> none = maker.of();
print(none.kind() + " " + maker.of<Animal>(new Dog()));
