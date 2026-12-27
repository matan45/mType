// MYT-752: each constructor of the class finds the type arguments of
// `new K<>(...)` for itself, from the arguments and the target. The one that
// `new K<Dog>(...)` runs is chosen then.
import * from "../../lib/primitives/Int.mt";

class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Rock { public constructor() { } }

class K<T> {
    public string made;
    public constructor(T a, int b) { this.made = "T int"; }
    public constructor(Object a, float b) { this.made = "Object float"; }
    public constructor(T a) { this.made = "T"; }
    public constructor(Dog a) { this.made = "Dog"; }
}
class Pair<A, B> {
    public string made;
    public constructor(A a, int n) { this.made = "A"; }
    public constructor(B b, float n) { this.made = "B"; }
}
class Pet<T extends Animal> {
    public T? pet;
    public constructor(T pet) { this.pet = pet; }
    public constructor() { }
}
class Private<T> {
    public string made;
    public constructor(T a) { this.made = "public"; }
    private constructor(Dog a) { this.made = "private"; }
}

function which(K<Dog> k): string { return "dogs"; }
function which(K<Int> k): string { return "ints"; }

Dog dog = new Dog();
Rock rock = new Rock();
K<Dog> k = new K<>(dog, 2);
print(k.made + " " + new K<Dog>(dog, 2).made + " " + (k isClassOf K<Dog>));
k = new K<>(rock, 2);
print(k.made + " " + new K<Dog>(rock, 2).made + " " + (k isClassOf K<Dog>));
print(new K<>(rock).made + " " + new K<>(dog).made + " " + new K<>(5).made);
Pair<Dog, Rock> pair = new Pair<>(rock, 2);
print(pair.made + " " + new Pair<Dog, Rock>(rock, 2).made + " " + (pair isClassOf Pair<Dog, Rock>));
pair = new Pair<>(dog, 2);
print(pair.made + " " + new Pair<Dog, Rock>(dog, 2).made);
Pet<Dog> pet = new Pet<>(dog);
print((pet isClassOf Pet<Dog>) + " " + (new Pet<>(dog) isClassOf Pet<Dog>));
pet = new Pet<>();
print((pet isClassOf Pet<Dog>) + " " + (pet.pet == null));
Private<Dog> open = new Private<>(dog);
print(open.made);

// The type of one that is an argument itself is that of the constructor it runs.
print(which(new K<>(dog, 2)) + " " + which(new K<>(5, 2)));
print(new K<>(new K<>(dog, 2), 2).made + " " + (new K<>(new K<>(dog, 2), 2) isClassOf K<K<Dog>>));
