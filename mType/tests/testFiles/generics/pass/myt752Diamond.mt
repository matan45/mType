// MYT-752: `new K<>(...)` takes its type arguments from its arguments and its
// target, as a call of a generic function does, and makes the same object as
// `new K<Dog>(...)`.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashMap.mt";

class Animal { public constructor() { } public function name(): string { return "animal"; } }
class Dog extends Animal { public constructor() : super() { } @Override public function name(): string { return "dog"; } }
interface Source<T> { function get(): T; }
class Base<T> { public constructor() { } }
class K<T> extends Base<T> implements Source<T> {
    public T v;
    public constructor(T v) : super() { this.v = v; }
    public function get(): T { return this.v; }
    public function copy(): K<T> { return new K<>(this.v); }
    public function <R> with(R other): K<R> { K<R> made = new K<>(other); return made; }
}
class Empty<T> { }
class Pair<A, B> { public A a; public B b; public constructor(A a, B b) { this.a = a; this.b = b; } }
class All<T> { public T[] all; public constructor(T[] all) { this.all = all; } }
value class Point<T> { public T v; public constructor(T v) { this.v = v; } }
class Holder {
    public K<Dog> own = new K<>(new Dog());
    public static Empty<Dog> shared = new Empty<>();
    public Empty<Int>? later;
    public constructor(K<Dog> own) { this.own = own; this.later = new Empty<>(); }
}
class Kennel extends Holder { public constructor() : super(new K<>(new Dog())) { } }

function isDogs(Object? o): bool { return o isClassOf K<Dog>; }
function take(K<Dog> k): string { return k.get().name(); }
function choose(K<Dog> k): string { return "dog"; }
function choose(K<Int> k): string { return "int"; }
function <T> same(T a): T { return a; }
function make(): K<Dog> { return new K<>(new Dog()); }
function async later(): Promise<K<Dog>> { return new K<>(new Dog()); }
interface Maker { function make(): Empty<Dog>; }

function async main(): Promise<void> {
    Dog dog = new Dog();
    bool yes = true;

    // The arguments, without a target and with one.
    print(isDogs(new K<>(dog)) + " " + (new K<>(5) isClassOf K<Int>) + " " + (new K<>("a") isClassOf K<String>));
    K<Dog> declared = new K<>(dog);
    print(isDogs(declared) + " " + declared.get().name() + " " + new K<>(dog).get().name());
    Source<Dog> source = new K<>(dog);
    Base<Dog> base = new K<>(dog);
    print(isDogs(source) + " " + isDogs(base));
    Pair<Dog, Int> pair = new Pair<>(dog, 5);
    print((pair isClassOf Pair<Dog, Int>) + " " + (pair.b + 1));
    print(new All<>([dog, dog]) isClassOf All<Dog>);
    print((new All<>([new Dog(), new Animal()]) isClassOf All<Object>) + " " + new All<>([dog, new Holder(declared)]).all.length);
    All<Animal> animals = new All<>([new Dog(), new Animal()]);
    print(animals isClassOf All<Animal>);
    print(new Point<>(5) isClassOf Point<Int>);

    // The target alone.
    Empty<Dog> empty = new Empty<>();
    print((empty isClassOf Empty<Dog>) + " " + (empty isClassOf Empty<Int>));
    empty = new Empty<>();
    print((empty isClassOf Empty<Dog>) + " " + (Holder::shared isClassOf Empty<Dog>));
    K<Dog?> nullable = new K<>(null);
    print(nullable.get() == null);
    K<Int?> number = new K<>(5);
    print(number.get() == 5);
    K<Dog>? maybe = yes ? new K<>(dog) : null;
    print(isDogs(maybe));
    Empty<Dog>[] row = [new Empty<>(), new Empty<>()];
    row[1] = new Empty<>();
    print((row[0] isClassOf Empty<Dog>) + " " + (row[1] isClassOf Empty<Dog>));
    Maker maker = () -> new Empty<>();
    print(maker.make() isClassOf Empty<Dog>);
    print((Empty<Dog>) new Empty<>() isClassOf Empty<Dog>);

    // Fields, arguments, results.
    Kennel kennel = new Kennel();
    print(isDogs(kennel.own) + " " + (kennel.later isClassOf Empty<Int>));
    kennel.own = new K<>(dog);
    print(isDogs(kennel.own) + " " + take(new K<>(dog)) + " " + choose(new K<>(dog)) + " " + choose(new K<>(5)));
    print(isDogs(make()) + " " + isDogs(await later()) + " " + isDogs(same(new K<>(dog))));
    K<K<Dog>> nested = new K<>(new K<>(dog));
    print(nested.get().get().name() + " " + isDogs(nested.get()));
    print(isDogs(declared.copy()) + " " + isDogs(new K<>(5).with(dog)));

    // The library's classes.
    List<Int> list = new ArrayList<>();
    list.add(1);
    Map<String, List<Int>> map = new HashMap<>();
    map.put("a", list);
    map.put("b", new ArrayList<>());
    print((list isClassOf ArrayList<Int>) + " " + (map isClassOf HashMap<String, List<Int>>));
    print((map.get("b") isClassOf List<Int>) + " " + (map.get("a")?.get(0) == 1));

    // Nothing says what T is.
    Object any = new Empty<>();
    print((any isClassOf Empty<Dog>) + " " + (any isClassOf Empty));
    print([new Empty<>()].length);
}

await main();
