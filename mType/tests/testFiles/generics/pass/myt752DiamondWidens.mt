// MYT-752: the target of `new K<>(...)` counts before what the arguments say,
// when all of them fit it: a Dog is an Animal, so a K<Animal> takes one. The
// object is the one that `new K<Animal>(...)` makes.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/functional/Function.mt";

interface Named { function name(): string; }
class Animal implements Named { public constructor() { } @Override public function name(): string { return "animal"; } }
class Dog extends Animal { public constructor() : super() { } @Override public function name(): string { return "dog"; } }
class Cat extends Animal { public constructor() : super() { } @Override public function name(): string { return "cat"; } }
class Rock { public constructor() { } }
interface Source<T> { function get(): T; }
class Base<T> { public constructor() { } }
class K<T> extends Base<T> implements Source<T> {
    public T v;
    public constructor(T v) : super() { this.v = v; }
    @Override public function get(): T { return this.v; }
}
class Same<T> { public T a; public T b; public constructor(T a, T b) { this.a = a; this.b = b; } }
class Pair<A, B> { public A a; public B b; public constructor(A a, B b) { this.a = a; this.b = b; } }
class Pet<T extends Animal> { public T v; public constructor(T v) { this.v = v; } }
class Row<T> { public T[] all; public constructor(T[] all) { this.all = all; } }
class Grid<T> { public T[][] all; public constructor(T[][] all) { this.all = all; } }
class Mapped<T> { public T v; public constructor(Function<T, T> f, T v) { this.v = f.apply(v); } }
class Both<T> { public K<T> k; public T v; public constructor(K<T> k, T v) { this.k = k; this.v = v; } }
class Maybe<T> { public T? v; public constructor(T? v) { this.v = v; } }
class Holder {
    public K<Animal> own = new K<>(new Dog());
    public static K<Animal> shared = new K<>(new Dog());
    public K<Animal>? later;
    public constructor(K<Animal> own) { this.own = own; this.later = new K<>(new Cat()); }
}
class Kennel extends Holder { public constructor() : super(new K<>(new Dog())) { } }

function ofAnimals(Object? o): bool { return o isClassOf K<Animal>; }
function take(K<Animal> k): string { return ofAnimals(k) + " " + k.get().name(); }
function takeSource(int n, Source<Animal>? k): bool { return ofAnimals(k); }
function <T> put(K<T> k, T other): bool { return ofAnimals(k); }
function make(): K<Animal> { return new K<>(new Dog()); }
function async later(): Promise<K<Animal>> { return new K<>(new Dog()); }
interface Maker { function make(): K<Animal>; }

function async main(): Promise<void> {
    Dog dog = new Dog();
    Cat cat = new Cat();
    Animal animal = dog;
    bool yes = true;

    // Stores.
    K<Animal> k = new K<>(new Dog());
    print(ofAnimals(k) + " " + (k isClassOf K<Dog>) + " " + k.get().name());
    k.v = cat;
    print(k.get().name());
    k = new K<>(cat);
    print(ofAnimals(k) + " " + k.get().name());
    Source<Animal> source = new K<>(dog);
    Base<Animal> base = new K<>(dog);
    K<Object> object = new K<>(dog);
    K<Named> named = new K<>(dog);
    print(ofAnimals(source) + " " + ofAnimals(base) + " " + (object isClassOf K<Object>) + " " + (named isClassOf K<Named>));
    Kennel kennel = new Kennel();
    print(ofAnimals(kennel.own) + " " + ofAnimals(kennel.later) + " " + ofAnimals(Holder::shared));
    kennel.own = new K<>(cat);
    Holder::shared = new K<>(cat);
    print(ofAnimals(kennel.own) + " " + ofAnimals(Holder::shared));

    // Arguments and results.
    print(take(new K<>(dog)) + ", " + takeSource(1, new K<>(dog)) + " " + put(new K<>(dog), animal));
    print(ofAnimals(make()) + " " + ofAnimals(await later()));
    Maker maker = () -> new K<>(dog);
    Maker block = () -> { return new K<>(cat); };
    print(ofAnimals(maker.make()) + " " + ofAnimals(block.make()));
    List<K<Animal>> list = new ArrayList<>();
    list.add(new K<>(dog));
    Map<String, K<Animal>> map = new HashMap<>();
    map.put("a", new K<>(cat));
    print(ofAnimals(list.get(0)) + " " + ofAnimals(map.get("a")));

    // Several arguments, with one type parameter and with two.
    Pair<Animal, Animal> pair = new Pair<>(new Dog(), new Cat());
    Same<Animal> same = new Same<>(new Dog(), new Cat());
    print((pair isClassOf Pair<Animal, Animal>) + " " + (same isClassOf Same<Animal>) + " " + same.b.name());
    Same<Object> any = new Same<>(dog, new Rock());
    Pair<Object, Dog> half = new Pair<>(dog, dog);
    print((any isClassOf Same<Object>) + " " + (half isClassOf Pair<Object, Dog>));

    // Bounds, arrays, lambdas.
    Pet<Animal> pet = new Pet<>(dog);
    print(pet isClassOf Pet<Animal>);
    Row<Animal> row = new Row<>([dog, dog]);
    row.all[0] = cat;
    Row<K<Animal>> rows = new Row<>([new K<>(dog), new K<>(cat)]);
    print((row isClassOf Row<Animal>) + " " + row.all[0].name() + " " + (rows isClassOf Row<K<Animal>>) + " " + ofAnimals(rows.all[1]));
    K<Animal>[] array = [new K<>(dog), new K<>(cat)];
    array[1] = new K<>(dog);
    print(ofAnimals(array[0]) + " " + ofAnimals(array[1]));
    Mapped<Animal> mapped = new Mapped<>(x -> new Cat(), dog);
    print((mapped isClassOf Mapped<Animal>) + " " + mapped.v.name());

    // One in another.
    K<K<Animal>> nested = new K<>(new K<>(dog));
    print((nested isClassOf K<K<Animal>>) + " " + ofAnimals(nested.get()));
    K<K<K<Animal>>> deep = new K<>(new K<>(new K<>(dog)));
    print(ofAnimals(deep.get().get()));
    Both<Animal> both = new Both<>(new K<>(dog), cat);
    print((both isClassOf Both<Animal>) + " " + ofAnimals(both.k));

    // Null.
    Maybe<Animal> maybe = new Maybe<>(null);
    K<Animal?> nullable = new K<>(dog);
    print((maybe isClassOf Maybe<Animal>) + " " + (nullable isClassOf K<Animal?>));

    // A conditional and a cast.
    K<Animal> either = yes ? new K<>(dog) : new K<>(cat);
    K<Animal>? orNull = yes ? new K<>(dog) : null;
    print(ofAnimals(either) + " " + ofAnimals(orNull) + " " + take(yes ? k : new K<>(dog)));
    print(ofAnimals((K<Animal>) new K<>(dog)));

    // Without a target, the nearest type that the arguments share.
    print((new Same<>(dog, cat) isClassOf Same<Animal>) + " " + (new Same<>(dog, new Rock()) isClassOf Same<Object>));
    print((new Both<>(new K<>(dog), cat) isClassOf Both<Animal>) + " " + new Same<>(dog, cat).b.name());
    print(new Same<>(new K<>(dog), new K<>(cat)).a.get().name() + " " + (new Same<>(new K<>(dog), k) isClassOf Same<K<Animal>>));
    print(ofAnimals(yes ? new K<>(dog) : new K<>(cat)) + " " + (new K<>(dog) isClassOf K<Dog>));
    print((new Grid<>([[], [dog]]) isClassOf Grid<Dog>) + " " + (new Row<>([dog, cat]) isClassOf Row<Object>));

    // A number is no Object, so no type takes it and a Dog: T stays unknown.
    print((new Same<>(dog, 5) isClassOf Same<Object>) + " " + new Same<>(5, "text").b + " " + new Same<>(1, 2.5).b);
    print((new Row<>([dog, 5]) isClassOf Row<Object>) + " " + new Row<>([1, 2.5]).all.length);
    print(new Grid<>([[dog], [cat]]).all.length + " " + new Grid<>([[1], [2.5]]).all.length);
}

await main();
