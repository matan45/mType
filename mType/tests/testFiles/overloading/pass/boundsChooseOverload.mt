// MYT-750: an overload whose bound the arguments break is no candidate, so the
// other one runs. First and the functions first* declare the bounded overload
// first, Last and last* declare it last.
import * from "../../lib/interfaces/Comparable.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Rock { public constructor() { } }
class Box<T> { public T item; public constructor(T item) { this.item = item; } }

function <T extends Animal> firstInt(T a, int b): string { return "animal"; }
function <T> firstInt(T a, float b): string { return "any"; }
function <T> lastInt(T a, float b): string { return "any"; }
function <T extends Animal> lastInt(T a, int b): string { return "animal"; }

function <T extends Animal> firstSame(T a, int b): string { return "animal"; }
function <T> firstSame(T a, T b): string { return "same"; }
function <T> lastSame(T a, T b): string { return "same"; }
function <T extends Animal> lastSame(T a, int b): string { return "animal"; }

// The result decides what + does.
function <T extends Animal> firstResult(T a, int b): int { return b; }
function <T> firstResult(T a, float b): string { return "r" + b; }
function <T> lastResult(T a, float b): string { return "r" + b; }
function <T extends Animal> lastResult(T a, int b): int { return b; }

function <T extends Animal> inArray(T[] a, int b): string { return "animals"; }
function <T> inArray(T[] a, float b): string { return "any"; }
function <T> inBox(Box<T> a, float b): string { return "any"; }
function <T extends Animal> inBox(Box<T> a, int b): string { return "animal"; }
function <T extends Comparable<T>> ordered(T a, int b): string { return "ordered"; }
function <T> ordered(T a, float b): string { return "any"; }
function <R, A extends Box<R>> boxOf(R a, A b, int c): string { return "box of it"; }
function <A, B> boxOf(A a, B b, float c): string { return "any"; }
function <T extends Animal> two(T a, T b): string { return "animal"; }
function <A, B> two(A a, B b): string { return "any"; }

class First {
    public constructor() { }
    public function <T extends Animal> pick(T a, int b): string { return "animal"; }
    public function <T> pick(T a, float b): string { return "any"; }
    public static function <T extends Animal> choose(T a, int b): string { return "animal"; }
    public static function <T> choose(T a, float b): string { return "any"; }
    public function unqualified(Rock rock): string { return pick(rock, 2) + " " + choose(rock, 2); }
}
class Last {
    public constructor() { }
    public function <T> pick(T a, float b): string { return "any"; }
    public function <T extends Animal> pick(T a, int b): string { return "animal"; }
    public static function <T> choose(T a, float b): string { return "any"; }
    public static function <T extends Animal> choose(T a, int b): string { return "animal"; }
}

// One overload of the parent, one of the child.
class Bounded { public static function <T extends Animal> choose(T a, int b): string { return "animal"; } }
class BelowBounded extends Bounded { public static function <T> choose(T a, float b): string { return "any"; } }
class Open { public static function <T> choose(T a, float b): string { return "any"; } }
class BelowOpen extends Open { public static function <T extends Animal> choose(T a, int b): string {
    return "animal"; }
}

// A class beside its interface: only the class has the second overload.
interface Picker { function <T extends Animal> pick(T a, int b): string; }
class Hand implements Picker {
    public constructor() { }
    @Override public function <T extends Animal> pick(T a, int b): string { return "animal"; }
    public function <T> pick(T a, float b): string { return "any"; }
}
interface Other { function <T> pick(T a, float b): string; }
class Hands extends Hand implements Other { public constructor() : super() { } }
function <X extends Picker, X extends Other> ofBoth(X x, Dog dog): string {
    return x.pick(dog, 2) + " " + x.pick(1, 2);
}

// A bound that names the type parameter of the class.
class Cage<T> {
    public constructor() { }
    public function <S extends T> put(S a, int b): string { return "fits"; }
    public function <S> put(S a, float b): string { return "any"; }
    public function own(T a): string { return put(a, 2) + " " + this.put(1, 2); }
}

// A type parameter of the caller, which has the name of the callee's.
function <T> ofAny(T a): string { return firstInt(a, 2) + " " + new Last().pick(a, 2) + " " + First::choose(a, 2); }
function <T extends Dog> ofDog(T a): string {
    return firstInt(a, 2) + " " + lastInt<T>(a, 2) + " " + Last::choose(a, 2);
}
function <U extends Animal, T extends U> ofBound(U u, T a): string { return firstInt(a, 2) + " " + lastInt(u, 2); }

Animal animal = new Animal();
Dog dog = new Dog();
Rock rock = new Rock();
Int one = new Int(1);

print(firstInt(1, 2) + " " + firstInt(rock, 2) + " " + firstInt("x", 2) + " " + firstInt(dog, 2) + " " +
    firstInt(dog, 2.5));
print(lastInt(1, 2) + " " + lastInt(rock, 2) + " " + lastInt("x", 2) + " " + lastInt(dog, 2) + " " +
    lastInt(dog, 2.5));
print(firstSame(1, 2) + " " + firstSame(one, one) + " " + firstSame(rock, rock) + " " + firstSame(dog, 2) + " " +
    firstSame(dog, dog));
print(lastSame(1, 2) + " " + lastSame(one, one) + " " + lastSame(rock, rock) + " " + lastSame(dog, 2) + " " +
    lastSame(dog, dog));
print(firstResult(rock, 2) + 1 + " " + (firstResult(dog, 2) + 1) + " " + (lastResult(rock, 2) + 1) + " " +
    (lastResult(dog, 2) + 1));
print(firstInt<Rock>(rock, 2) + " " + firstInt<Dog>(dog, 2) + " " + lastInt<Int>(one, 2) + " " +
    lastInt<Animal>(dog, 2));

Dog[] dogs = [dog];
Rock[] rocks = [rock];
print(inArray(dogs, 2) + " " + inArray(rocks, 2) + " " + inArray([1], 2) + " " + inArray([dog], 2));
print(inBox(new Box<Dog>(dog), 2) + " " + inBox(new Box<Rock>(rock), 2));
print(ordered(one, 2) + " " + ordered(3, 2) + " " + ordered("s", 2) + " " + ordered(animal, 2));
print(boxOf(rock, new Box<Rock>(rock), 2) + " " + boxOf(dog, new Box<Rock>(rock), 2) + " " + boxOf(rock, rock, 2));
print(two(dog, 1) + " " + two(1, 2));
Rock? noRock = null;
print(firstInt(noRock == null ? rock : noRock, 2));

print(new First().pick(1, 2) + " " + new First().pick(rock, 2) + " " + new First().pick(dog, 2) + " " +
    new First().pick<Rock>(rock, 2));
print(new Last().pick(1, 2) + " " + new Last().pick(rock, 2) + " " + new Last().pick(dog, 2) + " " +
    new Last().pick<Rock>(rock, 2));
print(First::choose(1, 2) + " " + First::choose(rock, 2) + " " + First::choose(dog, 2) + " " +
    First::choose<Rock>(rock, 2));
print(Last::choose(1, 2) + " " + Last::choose(rock, 2) + " " + Last::choose(dog, 2) + " " +
    Last::choose<Rock>(rock, 2));
print(new First().unqualified(rock));
print(BelowBounded::choose(rock, 2) + " " + BelowBounded::choose(dog, 2) + ", " + BelowOpen::choose(rock, 2) + " " +
    BelowOpen::choose(dog, 2));
Picker picker = new Hand();
print(picker.pick(dog, 2) + " " + new Hand().pick(dog, 2) + " " + new Hand().pick(rock, 2) + ", " +
    ofBoth(new Hands(), dog));
print(new Cage<Animal>().put(dog, 2) + " " + new Cage<Animal>().put(rock, 2) + " " + new Cage<Dog>().put(animal, 2) +
    ", " + new Cage<Dog>().own(dog));
print(ofAny(dog) + ", " + ofDog(dog) + ", " + ofBound(animal, dog));
