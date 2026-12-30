// MYT-43: the type arguments of a call, written or inferred, that satisfy the
// bounds of the function or method.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/interfaces/Comparable.mt";

class Animal { public constructor() { } public function name(): string { return "animal"; } }
class Dog extends Animal { public constructor() : super() { } @Override public function name(): string { return "dog"; } }
interface Named { function name(): string; }
class Tag implements Named { public constructor() { } public function name(): string { return "tag"; } }
class Box<T> { public T item; public constructor(T item) { this.item = item; } }

function <T extends Animal> nameOf(T one): string { return one.name(); }
function <T extends Animal> nameOrNone(T? one): string { return one == null ? "none" : one.name(); }
function <T extends Comparable<T>> larger(T a, T b): T { return a.compareTo(b) > 0 ? a : b; }
function <B extends Box<Animal>> inBox(B box): string { return box.item.name(); }
function <T extends Animal, B extends Box<T>> both(T one, B box): string { return one.name() + box.item.name(); }
interface Namer { function <T extends Named> tagged(T one): string; }
class Names implements Namer {
    public constructor() { }
    public function <T extends Named> tagged(T one): string { return one.name(); }
    public static function <T extends Named> of(T one): string { return one.name(); }
}
class Kennel<A extends Animal> {
    public constructor() { }
    public function <D extends A> add(D one): string { return one.name(); }
}

print(nameOf(new Dog()) + " " + nameOf<Animal>(new Dog()));
print(nameOrNone<Animal>(null) + " " + nameOrNone(new Dog()) + " " + nameOrNone<Dog>(null));
// A primitive counts as its box.
print(larger(3, 4) + " " + larger<Int>(6, 5) + " " + larger("a", "b"));
print(inBox(new Box<Animal>(new Dog())) + " " + both(new Dog(), new Box<Dog>(new Dog())));
Namer names = new Names();
print(names.tagged(new Tag()) + " " + new Names().tagged<Tag>(new Tag()) + " " + Names::of(new Tag()));
print(new Kennel<Animal>().add(new Dog()));

// The parent is the Comparable: T is a Person, for an Employee too.
class Person implements Comparable<Person> {
    public int age;
    public constructor(int age) { this.age = age; }
    @Override
    public function compareTo(Person other): int { return this.age - other.age; }
}
class Employee extends Person { public constructor(int age) : super(age) { } }
class Ages { public constructor() { } public function <T extends Comparable<T>> older(T a, T b): T { return larger(a, b); } }
Person older = larger(new Employee(30), new Employee(40));
print(older.age + " " + new Ages().older(new Employee(50), new Employee(20)).age + " "
    + larger<Person>(new Employee(1), new Person(2)).age);

// Only the lambda names R, so it is not known and the bound of A says nothing.
interface Step<A, R> { function run(A a): R; }
interface Steps { function <A extends Box<R>, R> take(A box, Step<A, R> step): R; }
class PlainSteps implements Steps {
    public constructor() { }
    public function <A extends Box<R>, R> take(A box, Step<A, R> step): R { return step.run(box); }
}
Steps steps = new PlainSteps();
print(steps.take(new Box<Int>(new Int(3)), box -> box.item));

// A type parameter satisfies a bound by its own.
function <U extends Dog> passOn(U one): string { return nameOf(one) + " " + nameOf<U>(one); }
function <U extends Comparable<U>> largest(U a, U b, U c): U { return larger(larger(a, b), c); }
class Pack<W extends Dog> {
    public constructor() { }
    public function lead(W one): string { return nameOf(one); }
}
print(passOn(new Dog()) + " " + largest(new Int(1), new Int(3), new Int(2)) + " " + new Pack<Dog>().lead(new Dog()));
