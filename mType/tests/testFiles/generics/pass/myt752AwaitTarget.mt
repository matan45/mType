// MYT-752: a call under `await` takes its type arguments from what the awaited
// value is used for. `Box<Int> box = await empty();` had to write them.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Bool.mt";

class Animal { public constructor() { } public function name(): string { return "animal"; } }
class Dog extends Animal { public constructor() : super() { } @Override public function name(): string { return "dog"; } }
class Box<T> {
    public T? item;
    public constructor(T? item) { this.item = item; }
    public function kind(): string {
        return this isClassOf Box<Int> ? "Int" : this isClassOf Box<Animal> ? "Animal" : this isClassOf Box<Dog> ? "Dog" : "?";
    }
}

function async <T> empty(): Promise<Box<T>> { return new Box<T>(null); }
function async <T> same(T one): Promise<T> { return one; }
function async <T> none(): Promise<T?> { return null; }
interface Source { function async <T> load(): Promise<Box<T>>; }
class Files implements Source {
    public constructor() { }
    public function async <T> load(): Promise<Box<T>> { return new Box<T>(null); }
}
function takes(Box<Dog> box): string { return box.kind(); }

function async returned(): Promise<Box<Dog>> { return await empty(); }
function async main(): Promise<Int> {
    Box<Int> numbers = await empty();
    print(numbers.kind());
    numbers = await empty();
    Box<Animal> animals = numbers.item == null ? await empty() : await empty();
    print(numbers.kind() + " " + animals.kind() + " " + takes(await empty()));
    Source source = new Files();
    Box<Dog> dogs = await source.load();
    print(dogs.kind() + " " + (await returned()).kind());
    Int? nothing = await none();
    print(nothing == null);
    // The argument decides; a Dog is an Animal.
    Animal animal = await same(new Dog());
    print(animal.name() + " " + (await same(new Dog())).name());
    return new Int(1);
}
await main();
Box<Int> outside = await empty();
print(outside.kind());
