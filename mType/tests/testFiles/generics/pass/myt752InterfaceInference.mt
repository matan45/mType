// MYT-752: a generic method called through an interface takes its type arguments
// from the arguments and from what the call is used for, as on a class. They used
// to stay unknown, and the result was not checked.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Collectors.mt";
import * from "../../lib/interfaces/List.mt";

class Animal { public constructor() { } public function name(): string { return "animal"; } }
class Dog extends Animal { public constructor() : super() { } @Override public function name(): string { return "dog"; } }
class Box<T> {
    public T? item;
    public constructor(T? item) { this.item = item; }
    public function kind(): string {
        return this isClassOf Box<Int> ? "Int" : this isClassOf Box<Animal> ? "Animal" : this isClassOf Box<Dog> ? "Dog" : "?";
    }
}

interface Emptier { function <T> empty(): Box<T>; }
interface Maker<K> extends Emptier {
    function <T> box(T item): Box<T>;
    function <T> box(T item, int copies): Box<T>;
    function <T> first(T[] items): Box<T>;
    function <T> keyed(K key, T item): Box<T>;
    function <T> none(): T?;
    function plain(int a): string;
}
class Boxes implements Maker<String> {
    public constructor() { }
    // The type parameter may have another name here.
    public function <A> box(A item): Box<A> { return new Box<A>(item); }
    public function <T> box(T item, int copies): Box<T> { return new Box<T>(item); }
    public function <T> first(T[] items): Box<T> { return new Box<T>(items[0]); }
    public function <T> keyed(String key, T item): Box<T> { return new Box<T>(item); }
    public function <T> empty(): Box<T> { return new Box<T>(null); }
    public function <T> none(): T? { return null; }
    public function plain(int a): string { return "plain " + a; }
}

Maker<String> maker = new Boxes();
print(maker.box(new Int(1)).kind() + " " + maker.box(new Dog()).kind() + " " + maker.box(new Dog(), 2).kind());
Box<Int> five = maker.box(5);
print(five.kind());
Box<Dog> noDog = maker.empty();
print(noDog.kind());
print(maker.box<Animal>(new Dog()).kind());
Dog[] dogs = [new Dog()];
print(maker.first(dogs).kind() + " " + maker.keyed("a", new Dog()).kind());
Int? number = maker.none();
print(number == null);
print(maker.plain(1));

// On a value typed by a type parameter, and in generic code.
function <M extends Maker<String>, T> through(M made, T item): Box<T> { return made.keyed("k", item); }
print(through(maker, new Dog()).kind());
print(through(new Boxes(), new Int(2)).kind());

// Nothing but a lambda names the R of `map`: it stays open, as before.
Int[] numbers = [1, 2, 3];
Int sum = Streams::of(numbers).map(x -> x * 2).reduce(0, (a, b) -> a + b);
print(sum);
print(Streams::of(numbers).collect(Collectors::toList<Int>()).size());
List<Int> listed = Streams::of(numbers).collect(Collectors::toList());
print(listed.get(2));

int found = 0;
for (int i = 0; i < 5000; i++) {
    if (maker.box(new Int(i)) isClassOf Box<Int>) { found++; }
}
print(found);
