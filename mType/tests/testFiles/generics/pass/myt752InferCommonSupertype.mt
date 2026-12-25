// MYT-752 (6): the arguments decide what T is, by the rule of `? :` when they
// differ. The type that the result is used for only has to accept it.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/collections/ArrayList.mt";

class Animal { public constructor() { } public function name(): string { return "animal"; } }
class Dog extends Animal { public constructor() : super() { } @Override public function name(): string { return "dog"; } }
class Cat extends Animal { public constructor() : super() { } @Override public function name(): string { return "cat"; } }

function <T> second(T a, T b): T { return b; }
function <T> isA(T a, T b, Object other): bool { return other isClassOf T; }
function <T> addTo(List<T> list, T item): int { list.add(item); return list.size(); }

// Both are Dogs; the result is assigned to an Animal.
Animal animal = second(new Dog(), new Dog());
print(animal.name());
print(isA(new Dog(), new Dog(), new Cat()));

// A Dog and a Cat: T is Animal.
print(second(new Dog(), new Cat()).name());
print(isA(new Dog(), new Cat(), new Animal()));
print(second(new Animal(), new Dog()).name());

// The list says that T is Animal, and a Dog is one.
ArrayList<Animal> animals = new ArrayList<Animal>();
print(addTo(animals, new Dog()));
print(addTo(animals, new Cat()));

// An int beside an Int.
Int three = new Int(3);
print(second(three, 4) + second(5, three));
String boxed = second("a", "b");
print(boxed);

// The list says that T is Object, which takes a Dog and an Int.
function <T> addBoth(List<T> list, T a, T b): int { list.add(a); list.add(b); return list.size(); }
print(addBoth(new ArrayList<Object>(), new Dog(), three));
