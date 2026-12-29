// MYT-752: the same for the call of a generic function or method: when what the
// arguments say does not fit the target, the target says it, if every argument
// fits that.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/functional/Function.mt";

class Animal { public constructor() { } public function name(): string { return "animal"; } }
class Dog extends Animal { public constructor() : super() { } @Override public function name(): string { return "dog"; } }
class Cat extends Animal { public constructor() : super() { } @Override public function name(): string { return "cat"; } }
class Rock { public constructor() { } }
class Box<T> { public T item; public constructor(T item) { this.item = item; } }
class Pair<T> { public T a; public T b; public constructor(T a, T b) { this.a = a; this.b = b; } }
interface Maker {
    function <T> box(T item): Box<T>;
    function <T> pair(T a, T b): Pair<T>;
}
class MakerImpl implements Maker {
    public constructor() { }
    @Override public function <T> box(T item): Box<T> { return new Box<T>(item); }
    @Override public function <T> pair(T a, T b): Pair<T> { return new Pair<T>(a, b); }
    public static function <T> of(T item): Box<T> { return new Box<T>(item); }
    public function own(): Box<Animal> { return box(new Dog()); }
}
class LoudMaker extends MakerImpl {
    public constructor() : super() { }
    @Override public function own(): Box<Animal> { return super.box(new Cat()); }
}

function <T> boxOf(T item): Box<T> { return new Box<T>(item); }
function <T> pairOf(T a, T b): Pair<T> { return new Pair<T>(a, b); }
function <T> fill(T item, int n): T[] { T[] all = new T[n]; all[0] = item; return all; }
function <T extends Animal> kept(T item): Box<T> { return new Box<T>(item); }
function <T> mapped(T item, Function<T, T> f): Box<T> { return new Box<T>(f.apply(item)); }
function async <T> later(T item): Promise<Box<T>> { return new Box<T>(item); }
function <T> same(T item): T { return item; }

function ofAnimals(Object? o): bool { return o isClassOf Box<Animal>; }
function take(Box<Animal> box): bool { return ofAnimals(box); }
function make(): Box<Animal> { return boxOf(new Dog()); }

function async main(): Promise<void> {
    Dog dog = new Dog();
    Cat cat = new Cat();
    bool yes = true;

    Box<Animal> box = boxOf(new Dog());
    print(ofAnimals(box) + " " + (box isClassOf Box<Dog>) + " " + box.item.name());
    box = boxOf(cat);
    print(ofAnimals(box) + " " + take(boxOf(dog)) + " " + ofAnimals(make()));
    Pair<Animal> pair = pairOf(dog, cat);
    Pair<Object> any = pairOf(dog, new Rock());
    print((pair isClassOf Pair<Animal>) + " " + (any isClassOf Pair<Object>));

    // Methods, of a class and of an interface.
    MakerImpl impl = new MakerImpl();
    Maker maker = impl;
    box = impl.box(dog);
    print(ofAnimals(box) + " " + ofAnimals(impl.own()) + " " + ofAnimals(new LoudMaker().own()));
    box = maker.box(dog);
    any = maker.pair(dog, new Rock());
    print(ofAnimals(box) + " " + (any isClassOf Pair<Object>) + " " + take(maker.box(cat)));
    box = MakerImpl::of(dog);
    print(ofAnimals(box));

    // One in another, bounds, lambdas, await, a conditional, a cast, elements.
    Box<Box<Animal>> nested = boxOf(boxOf(dog));
    print((nested isClassOf Box<Box<Animal>>) + " " + ofAnimals(nested.item));
    box = kept(dog);
    print(ofAnimals(box));
    box = mapped(dog, x -> new Cat());
    print(ofAnimals(box) + " " + box.item.name());
    box = await later(dog);
    print(ofAnimals(box));
    box = yes ? boxOf(dog) : boxOf(cat);
    print(ofAnimals(box) + " " + ofAnimals((Box<Animal>) boxOf(dog)) + " " + ofAnimals(same(box)));
    Box<Animal>[] row = [boxOf(dog), boxOf(cat)];
    row[1] = boxOf(dog);
    print(ofAnimals(row[0]) + " " + ofAnimals(row[1]));
    Animal[] animals = fill(dog, 2);
    animals[1] = cat;
    print(animals[0].name() + " " + animals[1].name());

    // The arguments say it where that fits.
    print((boxOf(dog) isClassOf Box<Dog>) + " " + (pairOf(dog, cat) isClassOf Pair<Animal>));
    Object object = boxOf(dog);
    print(object isClassOf Box<Dog>);
    print(ofAnimals(boxOf(new Box<Dog>(dog)).item) + " " + (pairOf(new Box<>(dog), new Box<>(cat)) isClassOf Pair<Box<Animal>>));
}

await main();
